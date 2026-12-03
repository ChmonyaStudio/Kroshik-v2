// Aimbot.cpp — v65 (ESP head first, bones only on aim, 33ms scan)
#include "Aimbot.h"
#include "Menu.h"
#include "Misc.h"
#include "ESP.h"
#include "Trace.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Vector.h"
#include "imgui/imgui.h"
#include "Entity.h"

#include <Windows.h>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <string>
#include <deque>
#include <mutex>
#include <algorithm>

extern void Log(const char* text);
namespace off = cs2_dumper::offsets::client_dll;

// ── LocalChat ────────────────────────────────────────────────────
namespace LocalChat {
    struct Entry {
        std::string text; ImU32 color;
        float life, maxLife, typewriterTimer, dropOffset;
    };
    static std::deque<Entry> s_entries;
    static std::mutex s_mtx;
    constexpr size_t kMaxEntries = 6;

    struct BurmaldaState { float life = 0.f, maxLife = 1.5f; int value = 67; ImVec2 pos; };
    static BurmaldaState s_burmalda;
    static int g_burmaldaScore = 0;

    void TriggerBurmalda(ImVec2 c) {
        s_burmalda.life = s_burmalda.maxLife;
        s_burmalda.pos = c;
        g_burmaldaScore += 67;
    }

    void LogMsg(const std::string& t, ImU32 col = IM_COL32(255, 255, 255, 255), float life = 4.f) {
        std::lock_guard<std::mutex> lk(s_mtx);
        Entry e; e.text = t; e.color = col; e.life = life; e.maxLife = life;
        e.typewriterTimer = 0.f; e.dropOffset = -20.f;
        s_entries.push_back(e);
        if (s_entries.size() > kMaxEntries) s_entries.pop_front();
    }

    void Draw() {
        float dt = ImGui::GetIO().DeltaTime;
        if (dt <= 0.f) dt = 0.016f;
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImFont* font = ImGui::GetFont();
        if (!dl || !font) return;
        ImGuiIO& io = ImGui::GetIO();

        std::lock_guard<std::mutex> lk(s_mtx);
        if (!s_entries.empty()) {
            float fs = ImGui::GetFontSize() * 1.15f;
            float x = 20.f, startY = io.DisplaySize.y - 300.f;
            for (auto& e : s_entries) {
                e.life -= dt;
                if (e.life <= 0.f) continue;
                if (e.dropOffset < 0.f) {
                    e.dropOffset += 150.f * dt;
                    if (e.dropOffset > 0.f) e.dropOffset = 0.f;
                }
                size_t vis = e.text.size();
                if (e.typewriterTimer < (float)e.text.size()) {
                    e.typewriterTimer += 40.f * dt;
                    vis = (size_t)e.typewriterTimer;
                    if (vis > e.text.size()) vis = e.text.size();
                }
                std::string disp = e.text.substr(0, vis);
                float a = (e.life < 0.5f) ? (e.life / 0.5f) : 1.f;
                int ai = (int)(((e.color >> 24) & 0xFF) * a);
                ImU32 col = (e.color & 0x00FFFFFF) | (ai << 24);
                float y = startY + e.dropOffset;
                dl->AddText(font, fs, ImVec2(x + 1.5f, y + 1.5f), IM_COL32(0, 0, 0, ai), disp.c_str());
                dl->AddText(font, fs, ImVec2(x, y), col, disp.c_str());
                startY += fs + 6.f;
            }
            s_entries.erase(std::remove_if(s_entries.begin(), s_entries.end(),
                [](const Entry& e) { return e.life <= 0.f; }), s_entries.end());
        }

        if (s_burmalda.life > 0.f) {
            s_burmalda.life -= dt;
            float r = s_burmalda.life / s_burmalda.maxLife;
            if (r < 0.f) r = 0.f;
            float a = 1.f;
            if (r > 0.8f) a = (1.f - r) * 5.f;
            else if (r < 0.3f) a = r / 0.3f;
            a = a < 0.f ? 0.f : (a > 1.f ? 1.f : a);
            float sc = (r > 0.8f) ? (2.f - (r - 0.8f) * 5.f) : (r < 0.2f ? r / 0.2f : 1.f);
            float sz = ImGui::GetFontSize() * 5.f * sc;
            char buf[16]; snprintf(buf, sizeof(buf), "%d", s_burmalda.value);
            ImVec2 ts = font->CalcTextSizeA(sz, FLT_MAX, 0.f, buf);
            float cx = s_burmalda.pos.x - ts.x * 0.5f;
            float cy = s_burmalda.pos.y - ts.y * 0.5f - 100.f;
            ImU32 gold = IM_COL32(255, 215, 0, (int)(255 * a));
            ImU32 red  = IM_COL32(200, 0, 0, (int)(255 * a));
            for (float dx = -4.f; dx <= 4.f; dx += 4.f)
                for (float dy = -4.f; dy <= 4.f; dy += 4.f)
                    if (dx != 0.f || dy != 0.f)
                        dl->AddText(font, sz, ImVec2(cx + dx, cy + dy), red, buf);
            dl->AddText(font, sz, ImVec2(cx, cy), gold, buf);
        }
    }
}

namespace Aimbot {

static void L(const char* fmt, ...) {
    char b[512]; va_list a; va_start(a, fmt);
    vsnprintf(b, sizeof(b), fmt, a); va_end(a); Log(b);
}

static Target     s_lastTarget{};
static ULONGLONG  s_lastLog = 0, s_lastDiag = 0, s_lastShotTime = 0, s_lastHitEvent = 0;
static ULONGLONG  s_lastScan = 0;
static bool       s_traceOk = false;

static uintptr_t ClientBase() {
    static uintptr_t c = 0;
    if (!c) c = (uintptr_t)GetModuleHandleA("client.dll");
    return c;
}
static inline bool IsPtr(uintptr_t p) {
    return p >= 0x10000ull && p <= 0x00007FFFFFFFFFFFull;
}
template<typename T>
static T RR(uintptr_t a, T d = T{}) {
    if (!IsPtr(a)) return d;
    __try { return *(T*)a; } __except (EXCEPTION_EXECUTE_HANDLER) { return d; }
}
static bool SF32(uintptr_t a, float v) {
    if (!IsPtr(a)) return false;
    __try { *(float*)a = v; return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool KeyDown(int vk) {
    return vk > 0 && vk <= 255 && (GetAsyncKeyState(vk) & 0x8000) != 0;
}
static float Norm(float a) {
    while (a > 180.f) a -= 360.f;
    while (a < -180.f) a += 360.f;
    return a;
}
static float Adiff(float a, float b) { return Norm(a - b); }

static void CalcAngle(const Vector3& s, const Vector3& d, float& p, float& y) {
    float dx = d.x - s.x, dy = d.y - s.y, dz = d.z - s.z;
    float hyp = sqrtf(dx * dx + dy * dy);
    if (hyp < 0.001f) hyp = 0.001f;
    p = atan2f(-dz, hyp) * 57.295779513f;
    y = atan2f(dy, dx) * 57.295779513f;
}

static uintptr_t LocalPawn() {
    uintptr_t c = ClientBase(); if (!c) return 0;
    uintptr_t p = RR<uintptr_t>(c + off::dwLocalPlayerPawn, 0);
    return IsPtr(p) ? p : 0;
}
static bool Alive() {
    uintptr_t p = LocalPawn();
    if (!IsPtr(p)) return false;
    int hp = RR<int>(p + OffsetsEx::BaseEntity::m_iHealth, 0);
    if (hp <= 0 || hp > 200) return false;
    return RR<uint8_t>(p + OffsetsEx::BaseEntity::m_lifeState, 0) == 0;
}

enum HitboxKind { HB_HEAD = 0, HB_CHEST = 1, HB_STOMACH = 2 };

static bool BoneOk(const Vector3& v) {
    return !v.IsZero()
        && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z)
        && fabsf(v.x) < 1e5f && fabsf(v.y) < 1e5f && fabsf(v.z) < 1e5f;
}

// Prefer ESP cached head; bones only if multi-hitbox needed
static bool GetHitboxes(uintptr_t pawn, int espIndex, bool needMulti, Vector3 out[3]) {
    out[0] = out[1] = out[2] = {};

    // cheap path: ESP head already computed without bones
    if (espIndex >= 0) {
        Vector3 h = ESP::GetPlayerHead(espIndex);
        if (BoneOk(h)) {
            out[HB_HEAD] = h;
            out[HB_CHEST] = h; out[HB_CHEST].z -= 14.f;
            out[HB_STOMACH] = h; out[HB_STOMACH].z -= 24.f;
            if (!needMulti) return true;
        }
    }

    static const int32_t idx[5] = { 6, 5, 4, 3, 2 };
    Vector3 b[5]{};
    int got = Get::BonePositions((intptr_t)pawn, idx, b, 5);
    if (got <= 0) {
        Vector3 head = Get::PlayerHeadPos((intptr_t)pawn);
        if (!BoneOk(head)) return BoneOk(out[HB_HEAD]);
        out[HB_HEAD] = head;
        out[HB_CHEST] = head; out[HB_CHEST].z -= 12.f;
        out[HB_STOMACH] = head; out[HB_STOMACH].z -= 22.f;
        return true;
    }

    Vector3 head = b[0], neck = b[1], s3 = b[2], s2 = b[3], s1 = b[4];
    if (BoneOk(head)) out[HB_HEAD] = head;
    else if (BoneOk(neck)) { out[HB_HEAD] = neck; out[HB_HEAD].z += 4.f; }
    else if (BoneOk(s3)) { out[HB_HEAD] = s3; out[HB_HEAD].z += 8.f; }

    if (BoneOk(s3) && BoneOk(s2))
        out[HB_CHEST] = { (s3.x+s2.x)*0.5f, (s3.y+s2.y)*0.5f, (s3.z+s2.z)*0.5f };
    else if (BoneOk(s3)) out[HB_CHEST] = s3;
    else if (BoneOk(s2)) out[HB_CHEST] = s2;

    if (BoneOk(s1)) out[HB_STOMACH] = s1;
    else if (BoneOk(s2)) { out[HB_STOMACH] = s2; out[HB_STOMACH].z -= 5.f; }

    return BoneOk(out[HB_HEAD]) || BoneOk(out[HB_CHEST]) || BoneOk(out[HB_STOMACH]);
}

static Target FindBestTarget(int mode) {
    Target best{};
    bool rage = (mode == MODE_RAGE);
    int localTeam = ESP::GetLocalTeam();
    if (localTeam != 2 && localTeam != 3) return best;

    Vector3 eye = ESP::GetLocalEye();
    if (eye.IsZero()) return best;

    uintptr_t localPawn = LocalPawn();
    uintptr_t c = ClientBase(); if (!c) return best;
    uintptr_t va = c + off::dwViewAngles;
    float curP = RR<float>(va + 0, 0.f);
    float curY = RR<float>(va + 4, 0.f);

    float maxFov   = rage ? 360.f : Menu::Legit::Fov;
    bool teamCheck = rage ? Menu::HvH::TeamCheck : Menu::Legit::TeamCheck;
    bool visCheck  = rage ? false : Menu::Legit::VisibleCheck;
    float maxDist  = rage ? 200.f : Menu::Legit::MaxDistance;
    float minDist  = Menu::Legit::MinDistance;
    bool wallCheck = rage ? false : Menu::Legit::WallCheck;

    bool hHead = rage ? Menu::HvH::HitboxHead    : Menu::Legit::HitboxHead;
    bool hCh   = rage ? Menu::HvH::HitboxChest   : Menu::Legit::HitboxChest;
    bool hSt   = rage ? Menu::HvH::HitboxStomach : Menu::Legit::HitboxStomach;
    if (!hHead && !hCh && !hSt) hHead = true;
    bool needMulti = (hCh || hSt);

    int count = ESP::GetPlayerCount();
    if (count <= 0) return best;

    int scanned = 0, validEnemy = 0, inFov = 0, blocked = 0;

    for (int i = 0; i < count; ++i) {
        uintptr_t pawn = ESP::GetPlayerPawn(i);
        if (!IsPtr(pawn)) continue;
        ++scanned;

        uint8_t team = ESP::GetPlayerTeam(i);
        if (team != 2 && team != 3) continue;
        if (teamCheck && (int)team == localTeam) continue;

        int hp = RR<int>(pawn + OffsetsEx::BaseEntity::m_iHealth, 0);
        if (hp <= 0 || hp > 200) continue;
        if (RR<uint8_t>(pawn + OffsetsEx::BaseEntity::m_lifeState, 0) != 0) continue;
        ++validEnemy;

        Vector3 hb[3];
        if (!GetHitboxes(pawn, i, needMulti, hb)) continue;

        Vector3 ap{};
        float bestFov = 1e9f;
        int bestHb = 6;
        auto consider = [&](const Vector3& pt, int hbId) {
            if (!BoneOk(pt)) return;
            float p, y; CalcAngle(eye, pt, p, y);
            float fov = sqrtf(Adiff(p, curP)*Adiff(p, curP) + Adiff(y, curY)*Adiff(y, curY));
            if (fov < bestFov) { bestFov = fov; ap = pt; bestHb = hbId; }
        };
        if (hHead) consider(hb[HB_HEAD], 6);
        if (hCh)   consider(hb[HB_CHEST], 4);
        if (hSt)   consider(hb[HB_STOMACH], 2);

        if (!BoneOk(ap) || bestFov > maxFov) continue;

        float dx = ap.x - eye.x, dy = ap.y - eye.y, dz = ap.z - eye.z;
        float dist = sqrtf(dx*dx + dy*dy + dz*dz) * 0.0254f;
        if (dist > maxDist || dist < minDist) continue;
        ++inFov;

        if (!rage && (visCheck || wallCheck)) {
            bool vis = ESP::GetPlayerVisible(i);
            if (!vis && wallCheck && s_traceOk) {
                __try {
                    Trace::Result tr = Trace::Raycast(eye, ap, localPawn);
                    bool hard = (tr.fraction < 0.97f) && (tr.entity != pawn) && !tr.penetrable;
                    if (!hard) vis = true;
                } __except (EXCEPTION_EXECUTE_HANDLER) {}
            }
            if (!vis) { ++blocked; continue; }
        }

        if (!best.valid || bestFov < best.fovDistance) {
            best.pawn = pawn;
            best.aimPoint = ap;
            best.eyePos = eye;
            best.hitbox = bestHb;
            best.fovDistance = bestFov;
            best.worldDistance = dist;
            best.health = hp;
            best.team = team;
            best.valid = true;
        }
    }

    ULONGLONG now = GetTickCount64();
    if (now - s_lastLog > 4000) {
        s_lastLog = now;
        L("[AIM] scan=%d valid=%d inFov=%d blocked=%d best=%s fov=%.2f",
            scanned, validEnemy, inFov, blocked, best.valid ? "YES" : "NO", best.fovDistance);
    }
    return best;
}

// ── hit tracking ─────────────────────────────────────────────────
static uintptr_t s_trackPawn = 0;
static std::string s_trackName = "enemy";
static int s_trackHp = -1;
static int s_trackHb = 6;

static void SetTrackedTarget(uintptr_t pawn, const char* name, int hb) {
    s_trackPawn = pawn;
    s_trackName = (name && name[0]) ? name : "enemy";
    s_trackHp = -1;
    s_trackHb = hb;
}

static void TrackHits() {
    if (!IsPtr(s_trackPawn)) return;
    uintptr_t localPawn = LocalPawn();
    int myHp = IsPtr(localPawn) ? RR<int>(localPawn + OffsetsEx::BaseEntity::m_iHealth, 0) : 0;
    int curHp = RR<int>(s_trackPawn + OffsetsEx::BaseEntity::m_iHealth, -1);
    if (s_trackHp < 0) { s_trackHp = curHp; return; }

    bool dead = (curHp <= 0) ||
        (RR<uint8_t>(s_trackPawn + OffsetsEx::BaseEntity::m_lifeState, 0) != 0);

    if (dead && s_trackHp > 0) {
        char buf[256];
        snprintf(buf, sizeof(buf), "KROSHIK > Killed %s [%s] (Me: %d HP)",
            s_trackName.c_str(), s_trackHb == 6 ? "HEAD" : "BODY", myHp);
        LocalChat::LogMsg(buf, IM_COL32(255, 50, 255, 255), 5.f);
        ::Misc::TriggerAutoEz(s_trackName, s_trackHp, "weapon", myHp, s_trackHb == 6, "weapon");
        if ((rand() % 100) < 15) {
            ImVec2 center(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
            LocalChat::TriggerBurmalda(center);
            char cb[128];
            snprintf(cb, sizeof(cb), "KROSHIK > BURMALDA +67 (Total: %d)", LocalChat::g_burmaldaScore);
            LocalChat::LogMsg(cb, IM_COL32(255, 215, 0, 255), 6.f);
        }
        s_trackHp = -1; s_trackPawn = 0;
        return;
    }
    if (curHp > 0 && curHp < s_trackHp) {
        ULONGLONG now = GetTickCount64();
        if (now - s_lastHitEvent < 250) { s_trackHp = curHp; return; }
        s_lastHitEvent = now;
        int dmg = s_trackHp - curHp;
        char buf[256];
        snprintf(buf, sizeof(buf), "KROSHIK > Hit %s [%s] -%d HP (Enemy: %d | Me: %d)",
            s_trackName.c_str(), s_trackHb == 6 ? "HEAD" : "BODY", dmg, curHp, myHp);
        LocalChat::LogMsg(buf, IM_COL32(255, 215, 0, 255), 4.f);
    }
    s_trackHp = curHp;
}

void Tick() {
    TrackHits();
    if (Menu::IsOpen() || !Alive()) return;

    int mode = Menu::Aim::Mode;
    bool rage = (mode == MODE_RAGE);
    bool enabled = rage ? Menu::HvH::Enabled : Menu::Legit::Enabled;
    if (!enabled) return;

    int aimKey = rage ? Menu::HvH::AimKey : Menu::Legit::AimKey;
    bool held = KeyDown(aimKey)
        || (rage && Menu::HvH::AutoFire)
        || (!rage && Menu::Legit::NoKeyRequired);
    if (!held) { s_lastTarget = {}; return; }

    ULONGLONG now = GetTickCount64();
    // 33ms scan — enough for aim, cheap on CPU
    if (now - s_lastScan >= 33 || !s_lastTarget.valid) {
        s_lastScan = now;
        s_lastTarget = FindBestTarget(mode);
    }
    if (!s_lastTarget.valid) return;

    s_lastTarget.eyePos = ESP::GetLocalEye();
    SetTrackedTarget(s_lastTarget.pawn, "enemy", s_lastTarget.hitbox);

    float outP, outY;
    CalcAngle(s_lastTarget.eyePos, s_lastTarget.aimPoint, outP, outY);

    uintptr_t c = ClientBase(); if (!c) return;
    uintptr_t va = c + off::dwViewAngles;
    float curP = RR<float>(va + 0, 0.f);
    float curY = RR<float>(va + 4, 0.f);

    if (!rage) {
        float smooth = Menu::Legit::Smooth;
        if (smooth < 1.f) smooth = 1.f;
        float dt = ImGui::GetIO().DeltaTime;
        if (dt <= 0.f) dt = 0.016f;
        float lerp = 1.f - expf(-dt * 60.f / smooth);
        if (lerp < 0.f) lerp = 0.f;
        if (lerp > 1.f) lerp = 1.f;
        outP = curP + Adiff(outP, curP) * lerp;
        outY = curY + Adiff(outY, curY) * lerp;
    }

    SF32(va + 0, outP);
    SF32(va + 4, outY);

    if (now - s_lastDiag > 2000) {
        s_lastDiag = now;
        L("[AIM-DIAG] valid=%d fov=%.2f", (int)s_lastTarget.valid, s_lastTarget.fovDistance);
    }
}

static constexpr uintptr_t CMD_BTNS = 0x58;
static constexpr uintptr_t CMD_ANG  = 0x40;
static constexpr uintptr_t MSV_BTNS = 0x50;

static void SetAttack(uintptr_t cmd, uintptr_t pawn) {
    const uint64_t bit = OffsetsEx::InputFlags::IN_ATTACK;
    if (cmd) {
        __try {
            *(uint64_t*)(cmd + CMD_BTNS) |= bit;
            *(uint64_t*)(cmd + CMD_BTNS + 8) |= bit;
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    if (IsPtr(pawn)) {
        uintptr_t msv = RR<uintptr_t>(pawn + OffsetsEx::BasePlayerPawn::m_pMovementServices, 0);
        if (IsPtr(msv)) {
            __try {
                *(uint64_t*)(msv + MSV_BTNS) |= bit;
                *(uint64_t*)(msv + MSV_BTNS + 8) |= bit;
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
    }
}

static void QuickStop(uintptr_t pawn) {
    if (!IsPtr(pawn)) return;
    uintptr_t msv = RR<uintptr_t>(pawn + OffsetsEx::BasePlayerPawn::m_pMovementServices, 0);
    if (!IsPtr(msv)) return;
    __try {
        *(float*)(msv + 0x1A0) = 0.f;
        *(float*)(msv + 0x1A4) = 0.f;
        *(float*)(msv + 0x1A8) = 0.f;
        const uint64_t moveMask =
            OffsetsEx::InputFlags::IN_FORWARD | OffsetsEx::InputFlags::IN_BACK |
            OffsetsEx::InputFlags::IN_MOVELEFT | OffsetsEx::InputFlags::IN_MOVERIGHT;
        *(uint64_t*)(msv + MSV_BTNS) &= ~moveMask;
        *(uint64_t*)(msv + MSV_BTNS + 8) &= ~moveMask;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

void OnCreateMove(void*, void* pCmd) {
    if (!pCmd) return;
    if (Menu::IsOpen() || !Alive()) return;

    uintptr_t cmd = (uintptr_t)pCmd;
    uintptr_t pawn = LocalPawn();
    if (!IsPtr(pawn)) return;

    int mode = Menu::Aim::Mode;
    bool rage = (mode == MODE_RAGE);
    bool enabled = rage ? Menu::HvH::Enabled : Menu::Legit::Enabled;
    if (!enabled) return;

    int aimKey = rage ? Menu::HvH::AimKey : Menu::Legit::AimKey;
    bool keyDown = KeyDown(aimKey);
    bool held = keyDown
        || (rage && Menu::HvH::AutoFire)
        || (!rage && Menu::Legit::NoKeyRequired);
    if (!held) return;

    if (rage ? Menu::HvH::QuickStop : Menu::Legit::QuickStop)
        QuickStop(pawn);

    Target t = s_lastTarget;
    if (t.valid) {
        t.eyePos = ESP::GetLocalEye();
        float aimP, aimY;
        CalcAngle(t.eyePos, t.aimPoint, aimP, aimY);
        if (!rage) {
            float smooth = Menu::Legit::Smooth;
            if (smooth < 1.f) smooth = 1.f;
            float dt = ImGui::GetIO().DeltaTime;
            if (dt <= 0.f) dt = 0.016f;
            float lerp = 1.f - expf(-dt * 60.f / smooth);
            if (lerp < 0.f) lerp = 0.f;
            if (lerp > 1.f) lerp = 1.f;
            float curP = RR<float>(cmd + CMD_ANG + 0, 0.f);
            float curY = RR<float>(cmd + CMD_ANG + 4, 0.f);
            aimP = curP + Adiff(aimP, curP) * lerp;
            aimY = curY + Adiff(aimY, curY) * lerp;
        }
        __try {
            *(float*)(cmd + CMD_ANG + 0) = aimP;
            *(float*)(cmd + CMD_ANG + 4) = aimY;
            *(float*)(cmd + CMD_ANG + 8) = 0.f;
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    bool wantFire = rage ? Menu::HvH::AutoFire : Menu::Legit::Triggerbot;
    if (!wantFire || !t.valid) return;
    if (!rage && !keyDown && !Menu::Legit::NoKeyRequired) return;

    int tapDelay = rage ? Menu::HvH::TapDelay : Menu::Legit::TapDelay;
    if (tapDelay < 50) tapDelay = 50;
    ULONGLONG now = GetTickCount64();
    if (now - s_lastShotTime >= (ULONGLONG)tapDelay) {
        s_lastShotTime = now;
        SetAttack(cmd, pawn);
    }
}

void ApplyToCmd(void*) {}
void ForceRelease() { s_lastTarget = {}; }
bool HasTarget() { return s_lastTarget.valid; }
Target GetCurrentTarget() { return s_lastTarget; }
bool IsTraceReady() { return s_traceOk; }

bool IsActive() {
    if (Menu::IsOpen()) return false;
    int mode = Menu::Aim::Mode;
    bool rage = (mode == MODE_RAGE);
    bool enabled = rage ? Menu::HvH::Enabled : Menu::Legit::Enabled;
    if (!enabled || !Alive()) return false;
    int aimKey = rage ? Menu::HvH::AimKey : Menu::Legit::AimKey;
    return KeyDown(aimKey)
        || (rage && Menu::HvH::AutoFire)
        || (!rage && Menu::Legit::NoKeyRequired);
}

void Init() {
    L("[Aimbot] Init v65");
    s_traceOk = Trace::Init();
    if (!s_traceOk) L("[Aimbot] Trace unavailable — vis via ESP only");
}
void Shutdown() { L("[Aimbot] Shutdown"); }

void OnRender() {
    LocalChat::Draw();

    int mode = Menu::Aim::Mode;
    bool rage = (mode == MODE_RAGE);
    bool enabled = rage ? Menu::HvH::Enabled : Menu::Legit::Enabled;
    if (!enabled) return;
    bool drawFov = rage ? true : Menu::Legit::DrawFov;
    if (!drawFov) return;

    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    float cx = io.DisplaySize.x * 0.5f;
    float cy = io.DisplaySize.y * 0.5f;
    float fov = rage ? 360.f : Menu::Legit::Fov;
    float halfH = io.DisplaySize.y * 0.5f;
    constexpr float screenFovY = 90.f;
    float r = halfH * tanf(fov * 0.5f * 3.14159265f / 180.f)
                    / tanf(screenFovY * 0.5f * 3.14159265f / 180.f);
    float maxR = (io.DisplaySize.x < io.DisplaySize.y ? io.DisplaySize.x : io.DisplaySize.y) * 0.5f - 4.f;
    if (r > maxR) r = maxR;
    if (r >= 4.f) {
        float a = rage ? 0.5f : Menu::Legit::FovCircleAlpha;
        dl->AddCircle(ImVec2(cx, cy), r, IM_COL32(255, 122, 26, (int)(a * 255)), 48, 1.5f);
    }
}

} // namespace Aimbot
