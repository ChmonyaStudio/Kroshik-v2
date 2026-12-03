// Movement.cpp — v28
#include "Movement.h"
#include "Menu.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Vector.h"

#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <cstdarg>

extern void Log(const char* text);
namespace off = cs2_dumper::offsets::client_dll;

namespace Movement {

    static constexpr uint64_t IN_JUMP = 1ULL << 1;
    static constexpr uint64_t IN_FORWARD = 1ULL << 3;
    static constexpr uint64_t IN_BACK = 1ULL << 4;
    static constexpr uint64_t IN_MOVELEFT = 1ULL << 9;
    static constexpr uint64_t IN_MOVERIGHT = 1ULL << 10;

    // CUserCmd::m_nButtons (CInButtonState) — value @ +0x58, changed @ +0x60
    static constexpr uintptr_t CMD_BTNS = 0x58;
    // CUserCmd viewangles (pitch/yaw/roll)
    static constexpr uintptr_t CMD_ANG = 0x40;
    // MovementServices::m_nButtons
    static constexpr uintptr_t MSV_BTNS = 0x50;

    static void L(const char* fmt, ...) {
        char b[512]; va_list a; va_start(a, fmt);
        vsnprintf(b, sizeof(b), fmt, a); va_end(a); Log(b);
    }

    static uintptr_t ClientBase() {
        static uintptr_t c = 0;
        if (!c) c = (uintptr_t)GetModuleHandleA("client.dll");
        return c;
    }
    static bool IsPtr(uintptr_t p) { return p >= 0x10000 && p < 0x7FFFFFFFFFFF; }

    template<typename T>
    static T RR(uintptr_t a, T d = T{}) {
        if (!IsPtr(a)) return d;
        __try { return *(T*)a; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return d; }
    }
    template<typename T>
    static bool RW(uintptr_t a, T v) {
        if (!IsPtr(a)) return false;
        __try { *(T*)a = v; return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    static uintptr_t LocalPawn() {
        uintptr_t c = ClientBase(); if (!c) return 0;
        uintptr_t p = RR<uintptr_t>(c + off::dwLocalPlayerPawn, 0);
        return IsPtr(p) ? p : 0;
    }
    static bool Alive(uintptr_t p) {
        if (!IsPtr(p)) return false;
        int hp = RR<int>(p + OffsetsEx::BaseEntity::m_iHealth, 0);
        if (hp <= 0 || hp > 1000) return false;
        return RR<uint8_t>(p + OffsetsEx::BaseEntity::m_lifeState, 1) == 0;
    }
    static bool OnGround(uintptr_t p) {
        return (RR<uint32_t>(p + OffsetsEx::BaseEntity::m_fFlags, 0) & 1) != 0;
    }
    static Vector3 Vel(uintptr_t p) {
        return RR<Vector3>(p + OffsetsEx::BaseEntity::m_vecVelocity, {});
    }

    static void OrCmdButton(uintptr_t cmd, uint64_t bit) {
        if (!IsPtr(cmd)) return;
        __try {
            uint64_t* v = (uint64_t*)(cmd + CMD_BTNS);
            uint64_t* c = (uint64_t*)(cmd + CMD_BTNS + 8);
            uint64_t old = *v;
            *v = old | bit;
            *c |= (old ^ *v);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    static void AndNotCmdButton(uintptr_t cmd, uint64_t bit) {
        if (!IsPtr(cmd)) return;
        __try {
            uint64_t* v = (uint64_t*)(cmd + CMD_BTNS);
            uint64_t* c = (uint64_t*)(cmd + CMD_BTNS + 8);
            uint64_t old = *v;
            *v = old & ~bit;
            *c |= (old ^ *v);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    static void OrMoveButton(uintptr_t pawn, uint64_t bit) {
        uintptr_t msv = RR<uintptr_t>(pawn + OffsetsEx::BasePlayerPawn::m_pMovementServices, 0);
        if (!IsPtr(msv)) return;
        __try {
            uint64_t* v = (uint64_t*)(msv + MSV_BTNS);
            uint64_t* c = (uint64_t*)(msv + MSV_BTNS + 8);
            *v |= bit;
            *c |= bit;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    // ── BHOP ─────────────────────────────────────────────────────────
    static void Bhop(uintptr_t pawn, uintptr_t cmd, bool needSpace) {
        bool space = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        if (needSpace && !space) return;

        // classic: hold jump only on ground frames
        if (OnGround(pawn)) {
            OrCmdButton(cmd, IN_JUMP);
            OrMoveButton(pawn, IN_JUMP);
        }
        else {
            AndNotCmdButton(cmd, IN_JUMP);
        }
    }

    // ── AUTOSTRAFE (yaw assist in air) ───────────────────────────────
    static float NormYaw(float a) {
        while (a > 180.f) a -= 360.f;
        while (a < -180.f) a += 360.f;
        return a;
    }

    static void AutoStrafe(uintptr_t pawn, uintptr_t cmd) {
        if (!Menu::Misc::AutoStrafe) return;
        if (OnGround(pawn)) return;

        // player strafes manually — don't fight
        if ((GetAsyncKeyState('A') & 0x8000) || (GetAsyncKeyState('D') & 0x8000))
            return;

        Vector3 v = Vel(pawn);
        float spd = sqrtf(v.x * v.x + v.y * v.y);
        if (spd < 20.f) return;

        float velYaw = atan2f(v.y, v.x) * (180.f / 3.14159265f);
        float curYaw = RR<float>(cmd + CMD_ANG + 4, 0.f);

        // optimal air-strafe: face ~±90° from velocity
        float a = NormYaw(velYaw + 90.f);
        float b = NormYaw(velYaw - 90.f);
        float dA = fabsf(NormYaw(a - curYaw));
        float dB = fabsf(NormYaw(b - curYaw));
        float target = (dA < dB) ? a : b;

        float delta = NormYaw(target - curYaw);
        // limit step so it doesn't spin like a spinbot
        const float maxStep = 15.f; // degrees per cmd
        if (delta > maxStep) delta = maxStep;
        if (delta < -maxStep) delta = -maxStep;

        RW<float>(cmd + CMD_ANG + 4, curYaw + delta);

        // also press forward a bit for air accel
        OrCmdButton(cmd, IN_FORWARD);
    }

    void Init() {
        L("[Movement] Init v28");
    }

    void OnCreateMove(void* pCmdVoid) {
        uintptr_t cmd = (uintptr_t)pCmdVoid;
        if (!IsPtr(cmd)) return;

        uintptr_t pawn = LocalPawn();
        if (!Alive(pawn)) return;

        if (Menu::Misc::PedalEnabled)
            Bhop(pawn, cmd, false);
        else if (Menu::Misc::BunnyHop)
            Bhop(pawn, cmd, true);

        AutoStrafe(pawn, cmd);

        static DWORD last = 0;
        if (GetTickCount() - last > 1500) {
            last = GetTickCount();
            Vector3 v = Vel(pawn);
            L("[MOVE] gnd=%d spd=%.0f bhop=%d as=%d",
                OnGround(pawn) ? 1 : 0,
                sqrtf(v.x * v.x + v.y * v.y),
                (int)(Menu::Misc::BunnyHop || Menu::Misc::PedalEnabled),
                (int)Menu::Misc::AutoStrafe);
        }
    }

    void Render() {}

} // namespace Movement