// AutoPeek.cpp — v7 (WASD-triggered return)
#include "AutoPeek.h"
#include "Menu.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Vector.h"
#include "CreateMoveHook.h"
#include "imgui/imgui.h"

#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstring>

extern void Log(const char* text);
namespace off = cs2_dumper::offsets::client_dll;

namespace AutoPeek {

    namespace Cmd {
        constexpr uintptr_t m_angViewAngles = 0x40;
        constexpr uintptr_t m_nButtons = 0x50;
        constexpr uintptr_t m_flForwardMove = 0x60;
        constexpr uintptr_t m_flSideMove = 0x64;
        constexpr uintptr_t m_flUpMove = 0x68;
    }

    constexpr uint64_t IN_FORWARD = 1ULL << 3;
    constexpr uint64_t IN_BACK = 1ULL << 4;
    constexpr uint64_t IN_MOVELEFT = 1ULL << 9;
    constexpr uint64_t IN_MOVERIGHT = 1ULL << 10;

    // ═══════════════════════════════════════════════════════════════
    //  STATE — новая логика
    // ═══════════════════════════════════════════════════════════════
    enum State {
        ST_IDLE = 0,      // peek-клавиша не зажата
        ST_ARMED,         // peek-клавиша зажата, peekPos записан
        ST_PEEKING,       // зажата WASD, игрок отходит
        ST_RETURNING,     // WASD отпущен, возвращаемся
    };

    struct PeekState {
        State   state = ST_IDLE;
        Vector3 pos{};
        Vector3 lastGoodPos{};
        DWORD   walkStart = 0;
        DWORD   lastLogMs = 0;
    };

    static PeekState s_peek;
    static uintptr_t s_localPawn = 0;
    static uintptr_t s_lastPawn = 0;

    static void L(const char* fmt, ...) {
        char buf[512];
        va_list ap; va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        Log(buf);
    }

    // ═══════════════════════════════════════════════════════════════
    //  HELPERS
    // ═══════════════════════════════════════════════════════════════
    static uintptr_t ClientBase() {
        static uintptr_t c = 0;
        if (!c) c = (uintptr_t)GetModuleHandleA("client.dll");
        return c;
    }

    template <typename T>
    static T RR(uintptr_t addr, T def = T{}) {
        if (!addr) return def;
        __try { return *reinterpret_cast<T*>(addr); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return def; }
    }

    template <typename T>
    static void RW(uintptr_t addr, T val) {
        if (!addr) return;
        __try { *reinterpret_cast<T*>(addr) = val; }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    static bool IsUserPtr(uintptr_t p) {
        return p >= 0x10000 && p < 0x7FFFFFFFFFFF && (p & 0x7) == 0;
    }

    static bool IsFinite3(const Vector3& v) {
        return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
    }
    static bool IsZero3(const Vector3& v) {
        return v.x == 0.f && v.y == 0.f && v.z == 0.f;
    }

    static uintptr_t GetLocalPawn() {
        uintptr_t c = ClientBase();
        if (!c) return 0;
        uintptr_t pawn = RR<uintptr_t>(c + off::dwLocalPlayerPawn, 0);
        return IsUserPtr(pawn) ? pawn : 0;
    }

    static bool IsAlive(uintptr_t pawn) {
        if (!IsUserPtr(pawn)) return false;
        int hp = RR<int>(pawn + OffsetsEx::BaseEntity::m_iHealth, 0);
        return hp > 0 && hp <= 1000;
    }

    static Vector3 GetOrigin(uintptr_t pawn) {
        Vector3 out{};
        if (!IsUserPtr(pawn)) return out;
        __try {
            uintptr_t sn = RR<uintptr_t>(pawn + OffsetsEx::BaseEntity::m_pGameSceneNode, 0);
            if (IsUserPtr(sn)) {
                Vector3 p = RR<Vector3>(sn + OffsetsEx::BaseEntity::m_vecAbsOrigin, Vector3{});
                if (IsFinite3(p) && !IsZero3(p) && fabsf(p.x) < 1e5f) {
                    s_peek.lastGoodPos = p;
                    return p;
                }
            }
            Vector3 p2 = RR<Vector3>(pawn + OffsetsEx::BasePlayerPawn::m_vOldOrigin, Vector3{});
            if (IsFinite3(p2) && !IsZero3(p2) && fabsf(p2.x) < 1e5f) {
                s_peek.lastGoodPos = p2;
                return p2;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        return s_peek.lastGoodPos;
    }

    static float GetViewYaw() {
        uintptr_t c = ClientBase();
        if (!c) return 0.f;
        float yaw = RR<float>(c + off::dwViewAngles + 4, 0.f);
        if (!std::isfinite(yaw) || fabsf(yaw) > 720.f) return 0.f;
        return yaw;
    }

    static bool IsKeyDown(int vk) {
        if (vk <= 0 || vk > 255) return false;
        return (GetAsyncKeyState(vk) & 0x8000) != 0;
    }

    static bool AnyWASD() {
        return IsKeyDown('W') || IsKeyDown('A') || IsKeyDown('S') || IsKeyDown('D');
    }

    static void NormalizeAngle(float& a) {
        while (a > 180.f) a -= 360.f;
        while (a < -180.f) a += 360.f;
    }

    static bool CfgEnabled() { return Menu::Misc::AutoPeek; }
    static int  CfgKey() { return Menu::Misc::AutoPeekKey; }

    // ═══════════════════════════════════════════════════════════════
    //  INIT / RESET / API
    // ═══════════════════════════════════════════════════════════════
    void Init() {
        memset(&s_peek, 0, sizeof(s_peek));
        s_localPawn = 0;
        s_lastPawn = 0;
        L("[AutoPeek] Init v7 (WASD-triggered return)");
    }

    void Reset() {
        if (s_peek.state != ST_IDLE) {
            L("[AutoPeek] Reset (state=%d)", (int)s_peek.state);
        }
        s_peek.state = ST_IDLE;
        s_peek.pos = {};
        s_peek.walkStart = 0;
    }

    bool IsActive() { return s_peek.state == ST_PEEKING || s_peek.state == ST_RETURNING; }
    bool GetPeekPos(float& x, float& y, float& z) {
        if (s_peek.state == ST_IDLE) return false;
        x = s_peek.pos.x; y = s_peek.pos.y; z = s_peek.pos.z;
        return true;
    }

    const char* GetStateStr() {
        switch (s_peek.state) {
        case ST_ARMED:     return "ARMED";
        case ST_PEEKING:   return "PEEKING";
        case ST_RETURNING: return "RETURNING";
        default:           return "IDLE";
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  TICK — state machine
    // ═══════════════════════════════════════════════════════════════
    void Tick() {
        if (!CfgEnabled()) {
            if (s_peek.state != ST_IDLE) Reset();
            return;
        }

        uintptr_t pawn = GetLocalPawn();
        if (!IsAlive(pawn)) {
            if (s_peek.state != ST_IDLE) Reset();
            s_lastPawn = 0;
            return;
        }

        if (pawn != s_lastPawn) {
            if (s_lastPawn != 0) Reset();
            s_lastPawn = pawn;
        }
        s_localPawn = pawn;

        bool  peekHeld = IsKeyDown(CfgKey());
        bool  wasdHeld = AnyWASD();
        DWORD now = GetTickCount();

        Vector3 cur = GetOrigin(pawn);

        switch (s_peek.state) {
        case ST_IDLE:
            if (peekHeld) {
                s_peek.state = ST_ARMED;
                s_peek.pos = cur;
                s_peek.walkStart = 0;
                L("[AutoPeek] ARMED (%.1f, %.1f, %.1f)", cur.x, cur.y, cur.z);
            }
            break;

        case ST_ARMED:
            if (!peekHeld) {
                // отпустили peek без пика — забываем
                L("[AutoPeek] DISARM (no peek)");
                Reset();
            }
            else if (wasdHeld) {
                s_peek.state = ST_PEEKING;
                L("[AutoPeek] PEEKING");
            }
            break;

        case ST_PEEKING:
            if (!peekHeld) {
                // отпустили peek во время пика — забываем
                L("[AutoPeek] DISARM (released peek during peek)");
                Reset();
            }
            else if (!wasdHeld) {
                // отпустили WASD — возвращаемся
                float dx = s_peek.pos.x - cur.x;
                float dy = s_peek.pos.y - cur.y;
                float dist = sqrtf(dx * dx + dy * dy);
                if (dist > 5.f) {
                    s_peek.state = ST_RETURNING;
                    s_peek.walkStart = now;
                    L("[AutoPeek] RETURNING (dist=%.1f)", dist);
                }
                else {
                    L("[AutoPeek] PEEKING -> ARMED (no dist)");
                    s_peek.state = ST_ARMED;
                }
            }
            break;

        case ST_RETURNING:
            if (!peekHeld) {
                L("[AutoPeek] DISARM (released peek during return)");
                Reset();
                break;
            }
            // Проверка прибытия — в PostThink (там точная позиция)
            // Здесь — только таймаут
            if (s_peek.walkStart && now - s_peek.walkStart > 8000) {
                L("[AutoPeek] RETURNING timeout");
                Reset();
            }
            break;
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  POSTTHINK — движение только в ST_RETURNING
    // ═══════════════════════════════════════════════════════════════
    void PostThink() {
        if (!CfgEnabled()) return;
        if (s_peek.state != ST_RETURNING) return;

        uintptr_t pawn = GetLocalPawn();
        if (!IsAlive(pawn)) { Reset(); return; }

        Vector3 cur = GetOrigin(pawn);
        if (IsZero3(cur)) return;

        float dx = s_peek.pos.x - cur.x;
        float dy = s_peek.pos.y - cur.y;
        float dist = sqrtf(dx * dx + dy * dy);

        // Прибыли
        if (dist < 4.0f) {
            __try {
                RW<float>(pawn + OffsetsEx::BaseEntity::m_vecVelocity + 0, 0.f);
                RW<float>(pawn + OffsetsEx::BaseEntity::m_vecVelocity + 4, 0.f);
                RW<float>(pawn + OffsetsEx::BaseEntity::m_vecVelocity + 8, 0.f);
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
            s_peek.state = ST_ARMED;
            L("[AutoPeek] ARRIVED -> ARMED");
            return;
        }

        float inv = 1.f / dist;
        float dirX = dx * inv;
        float dirY = dy * inv;

        float speed = Menu::Misc::AutoPeekSpeed;
        if (dist < 40.f) speed *= (dist / 40.f);
        if (speed < 20.f) speed = 20.f;

        __try {
            RW<float>(pawn + OffsetsEx::BaseEntity::m_vecVelocity + 0, dirX * speed);
            RW<float>(pawn + OffsetsEx::BaseEntity::m_vecVelocity + 4, dirY * speed);
            RW<float>(pawn + OffsetsEx::BaseEntity::m_vecVelocity + 8, 0.f);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}

        if (Menu::Misc::AutoPeekOldOriginFallback) {
            __try {
                Vector3 newPos = cur;
                float dt = ImGui::GetIO().DeltaTime;
                if (dt < 0.001f || dt > 0.1f) dt = 0.016f;
                newPos.x += dirX * speed * dt;
                newPos.y += dirY * speed * dt;
                RW<Vector3>(pawn + OffsetsEx::BasePlayerPawn::m_vOldOrigin, newPos);
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  ONCREATE MOVE — только в ST_RETURNING
    // ═══════════════════════════════════════════════════════════════
    void OnCreateMove(void* pCmd) {
        if (!pCmd || !CfgEnabled()) return;
        if (s_peek.state != ST_RETURNING) return;   // ★ только при возврате

        uintptr_t pawn = GetLocalPawn();
        if (!IsAlive(pawn)) { Reset(); return; }

        Vector3 cur = GetOrigin(pawn);
        if (IsZero3(cur)) return;

        float dx = s_peek.pos.x - cur.x;
        float dy = s_peek.pos.y - cur.y;
        float dist = sqrtf(dx * dx + dy * dy);

        if (dist < 4.0f) {
            RW<float>((uintptr_t)pCmd + Cmd::m_flForwardMove, 0.f);
            RW<float>((uintptr_t)pCmd + Cmd::m_flSideMove, 0.f);
            return;
        }

        float yaw = RR<float>((uintptr_t)pCmd + Cmd::m_angViewAngles + 4, 0.f);
        if (!std::isfinite(yaw)) yaw = GetViewYaw();
        NormalizeAngle(yaw);

        const float kPi = 3.14159265f;
        float yr = yaw * kPi / 180.f;
        float fwdX = cosf(yr), fwdY = sinf(yr);
        float rgtX = sinf(yr), rgtY = -cosf(yr);

        float fwdMove = dx * fwdX + dy * fwdY;
        float sideMove = dx * rgtX + dy * rgtY;

        float inv = 1.f / dist;
        float fwd = fwdMove * inv;
        float side = sideMove * inv;

        if (dist < 40.f) {
            float k = dist / 40.f;
            fwd *= k;
            side *= k;
        }

        float len = sqrtf(fwd * fwd + side * side);
        if (len > 1.f) { fwd /= len; side /= len; }

        RW<float>((uintptr_t)pCmd + Cmd::m_flForwardMove, fwd);
        RW<float>((uintptr_t)pCmd + Cmd::m_flSideMove, side);
        RW<float>((uintptr_t)pCmd + Cmd::m_flUpMove, 0.f);

        uint64_t* buttons = (uint64_t*)((uintptr_t)pCmd + Cmd::m_nButtons);
        if (buttons) {
            *buttons &= ~(IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT);
            if (fwd > 0.05f) *buttons |= IN_FORWARD;
            if (fwd < -0.05f) *buttons |= IN_BACK;
            if (side > 0.05f) *buttons |= IN_MOVERIGHT;
            if (side < -0.05f) *buttons |= IN_MOVELEFT;
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  RENDER — кольцо
    // ═══════════════════════════════════════════════════════════════
    void Render() {
        if (!CfgEnabled()) return;
        if (!Menu::Misc::AutoPeekDrawCircle) return;
        if (s_peek.state == ST_IDLE) return;
        if (!IsUserPtr(s_localPawn)) return;

        uintptr_t c = ClientBase();
        if (!c) return;

        float m[16] = {};
        __try {
            memcpy(m, (const void*)(c + off::dwViewMatrix), sizeof(m));
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return; }

        float sum = 0.f;
        for (int i = 0; i < 16; i++) sum += fabsf(m[i]);
        if (sum < 0.1f) return;

        ImGuiIO& io = ImGui::GetIO();
        float sw = io.DisplaySize.x, sh = io.DisplaySize.y;
        if (sw < 100 || sh < 100) return;

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        if (!dl) return;

        auto w2s = [&](const Vector3& w, float& sx, float& sy) -> bool {
            float cw = m[12] * w.x + m[13] * w.y + m[14] * w.z + m[15];
            if (cw < 0.001f) return false;
            float iw = 1.f / cw;
            float nx = (m[0] * w.x + m[1] * w.y + m[2] * w.z + m[3]) * iw;
            float ny = (m[4] * w.x + m[5] * w.y + m[6] * w.z + m[7]) * iw;
            sx = (sw * 0.5f) + (nx * sw * 0.5f);
            sy = (sh * 0.5f) - (ny * sh * 0.5f);
            return std::isfinite(sx) && std::isfinite(sy);
            };

        const float R = Menu::Misc::AutoPeekCircleRadius;
        const float thick = Menu::Misc::AutoPeekCircleThickness;
        const float alpha = Menu::Misc::AutoPeekCircleAlpha;
        const bool  glow = Menu::Misc::AutoPeekGlow;
        float* col = Menu::Misc::AutoPeekColor;

        const Vector3 center = s_peek.pos;
        const int SEG = 64;

        ImU32 baseR = (int)(col[0] * 255), baseG = (int)(col[1] * 255), baseB = (int)(col[2] * 255);
        // Цвет по статусу:
        switch (s_peek.state) {
        case ST_ARMED:     baseR = 100; baseG = 255; baseB = 100; break;   // зелёный
        case ST_PEEKING:   baseR = 255; baseG = 220; baseB = 60;  break;   // жёлтый
        case ST_RETURNING: baseR = 255; baseG = 100; baseB = 60;  break;   // оранжевый
        default: break;
        }

        ImU32 main = IM_COL32(baseR, baseG, baseB, (int)(alpha * 255));
        ImU32 fillIn = IM_COL32(baseR, baseG, baseB, (int)(alpha * 0.28f * 255));

        ImVec2 lowPts[SEG]; bool lowOk[SEG];
        ImVec2 topPts[SEG]; bool topOk[SEG];
        int lowCount = 0;

        const float H = 18.f;
        const float zBase = center.z + 1.f;
        const float zTop = center.z + 1.f + H;

        for (int i = 0; i < SEG; ++i) {
            float ang = (float)i / SEG * 2.f * 3.14159265f;
            float ox = cosf(ang) * R;
            float oy = sinf(ang) * R;
            Vector3 pLow = { center.x + ox, center.y + oy, zBase };
            Vector3 pTop = { center.x + ox, center.y + oy, zTop };
            float sx, sy;
            lowOk[i] = w2s(pLow, sx, sy);
            if (lowOk[i]) { lowPts[i] = ImVec2(sx, sy); lowCount++; }
            topOk[i] = w2s(pTop, sx, sy);
            if (topOk[i]) { topPts[i] = ImVec2(sx, sy); }
        }

        if (lowCount < SEG / 2) return;

        float cx, cy;
        bool centerOk = w2s({ center.x, center.y, zBase }, cx, cy);

        if (glow && centerOk) {
            ImVec2 poly[SEG]; int n = 0;
            for (int i = 0; i < SEG; ++i) if (lowOk[i]) poly[n++] = lowPts[i];
            if (n >= 3) dl->AddConvexPolyFilled(poly, n, fillIn);
        }

        if (glow) {
            for (int g = 5; g >= 1; --g) {
                float a = alpha * 0.12f * (1.f - (float)g / 6.f);
                ImU32 gc = IM_COL32(baseR, baseG, baseB, (int)(a * 255));
                for (int i = 0; i < SEG; ++i) {
                    int j = (i + 1) % SEG;
                    if (!lowOk[i] || !lowOk[j]) continue;
                    dl->AddLine(lowPts[i], lowPts[j], gc, thick + g * 1.6f);
                }
            }
        }

        for (int i = 0; i < SEG; ++i) {
            int j = (i + 1) % SEG;
            if (!lowOk[i] || !lowOk[j]) continue;
            dl->AddLine(lowPts[i], lowPts[j], main, thick);
        }

        for (int i = 0; i < SEG; ++i) {
            int j = (i + 1) % SEG;
            if (!topOk[i] || !topOk[j]) continue;
            ImU32 topCol = IM_COL32(baseR, baseG, baseB, (int)(alpha * 0.5f * 255));
            dl->AddLine(topPts[i], topPts[j], topCol, thick * 0.6f);
        }

        const int step = SEG / 12;
        for (int i = 0; i < SEG; i += step) {
            if (!lowOk[i] || !topOk[i]) continue;
            ImU32 edge = IM_COL32(baseR, baseG, baseB, (int)(alpha * 0.35f * 255));
            dl->AddLine(lowPts[i], topPts[i], edge, thick * 0.5f);
        }

        if (centerOk) {
            dl->AddCircleFilled(ImVec2(cx, cy), 3.f, main, 12);
        }
    }

} // namespace AutoPeek