// CreateMoveHook.cpp — v55 (Fixed for 2026-11-07 offsets)
#include "CreateMoveHook.h"
#include "Aimbot.h"
#include "AntiAim.h"
#include "AutoPeek.h"
#include "Menu.h"
#include "Movement.h"
#include "ESP.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp" // Твои новые оффсеты
#include "Vector.h"
#include "MinHook.h"
#include <Windows.h>
#include <intrin.h>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <cstdlib>

extern void Log(const char* text);
namespace off = cs2_dumper::offsets::client_dll;

namespace CreateMoveHook {

    bool g_bhop = false, g_autostrafe = false, g_edge_jump = false, g_silent_aim = false;

    static constexpr int kMaxVtSlots = 64; // Увеличили на всякий случай
    static constexpr int kPrologScan = 32;
    static constexpr ULONGLONG kHitTimeout = 700;

    static bool s_initialized = false, s_hookInstalled = false;
    static uintptr_t s_clientBase = 0, s_inputPtr = 0, s_vtable = 0, s_hookTarget = 0;
    static bool s_dumped = false, s_scanDone = false;

    static volatile bool s_confirmed = false;
    static volatile LONG s_createMoveCalls = 0;
    static volatile LONG s_realHits = 0;
    static volatile LONG s_sigOkHits = 0;
    static volatile LONG s_exceptions = 0;

    static ULONGLONG s_pendingSince = 0;
    static int s_pendingVt = -1;
    static int* s_candIdx = nullptr;
    static int* s_candScore = nullptr;
    static int s_candCount = 0, s_candCursor = 0;

    // ★ НОВОЕ: оффсет m_nButtons в CUserCmd (из OffsetsEx.hpp)
    // В новом патче он может быть другим, но пока используем 0x50 по умолчанию.
    // Если bhop не работает — попробуй 0x40, 0x48, 0x58.
    static constexpr uintptr_t kButtonsOffset = 0x50;

    static void L(const char* fmt, ...) {
        char buf[512]; va_list ap; va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap); Log(buf);
    }

    static uintptr_t ClientBase() {
        if (!s_clientBase) s_clientBase = (uintptr_t)GetModuleHandleA("client.dll");
        return s_clientBase;
    }

    static bool IsReadablePtr(uintptr_t p) {
        if (!p || p < 0x10000) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery((LPCVOID)p, &mbi, sizeof(mbi))) return false;
        return mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD));
    }

    template <typename T>
    static T RR(uintptr_t addr, T def = T{}) {
        if (!IsReadablePtr(addr)) return def;
        __try { return *reinterpret_cast<T*>(addr); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return def; }
    }

    static bool ReadCode(uintptr_t addr, void* out, size_t size) {
        if (!addr || addr < 0x10000) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery((LPCVOID)addr, &mbi, sizeof(mbi))) return false;
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
        DWORD p = mbi.Protect;
        if (!(p & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return false;
        __try { memcpy(out, (const void*)addr, size); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
        return true;
    }

    static int PrologScore(const uint8_t* c, int avail) {
        if (!c || avail < 4) return 0;
        if (c[0] == 0xCC || c[0] == 0xC3) return 0;
        if (c[0] == 0x90 && c[1] == 0x90 && c[2] == 0x90 && c[3] == 0x90) return 0;
        if (c[0] == 0 && c[1] == 0 && c[2] == 0 && c[3] == 0) return 0;
        int score = 0;
        // Классические прологи x64
        if (c[0] == 0x48 && c[1] == 0x89 && (c[2] == 0x5C || c[2] == 0x6C || c[2] == 0x74 || c[2] == 0x7C) && c[3] == 0x24) score += 40;
        if (c[0] == 0x4C && c[1] == 0x89 && (c[2] == 0x44 || c[2] == 0x4C || c[2] == 0x54 || c[2] == 0x5C || c[2] == 0x64 || c[2] == 0x6C || c[2] == 0x74 || c[2] == 0x7C) && c[3] == 0x24) score += 35;
        if (c[0] == 0x40 && c[1] == 0x55) score += 20;
        if (c[0] == 0x48 && c[1] == 0x8B && c[2] == 0xC4) score += 25;
        if (c[0] == 0x4C && c[1] == 0x8B && c[2] == 0xDC) score += 25;
        if (c[0] == 0x48 && c[1] == 0x81 && c[2] == 0xEC) score += 15;
        if (c[0] == 0x48 && c[1] == 0x83 && c[2] == 0xEC) score += 10;
        // Иногда CreateMove начинается с проверки на nullptr this
        if (c[0] == 0x48 && c[1] == 0x85 && c[2] == 0xC9) score += 30; // test rcx, rcx
        if (c[0] == 0x85 && c[1] == 0xD2) score += 20; // test edx, edx

        // Штрафы
        if (c[0] == 0xB0 && c[1] == 0x01 && c[2] == 0xC3) score -= 100; // mov al, 1; ret
        if (c[0] == 0x0F && c[1] == 0x28) score -= 50; // movaps
        if (c[0] == 0xF2 && c[1] == 0x41) score -= 50; // SSE
        if (c[0] == 0xC2) score -= 100; // ret imm
        if (score < 0) score = 0; if (score > 100) score = 100;
        return score;
    }

    static bool CheckThis(void* thisptr) { return s_inputPtr != 0 && (uintptr_t)thisptr == s_inputPtr; }

    // Обновленная проверка: cmd должен быть читаемым, и его m_nButtons тоже
    static bool CheckCmdReadable(void* cmd) {
        if (!IsReadablePtr((uintptr_t)cmd)) return false;
        // Проверяем, что по оффсету кнопок тоже читаемая память
        return IsReadablePtr((uintptr_t)cmd + kButtonsOffset);
    }

    using CreateMoveFn = __int64(__fastcall*)(void* thisptr, int slot, void* cmd, bool active);
    static CreateMoveFn s_origCreateMove = nullptr;

    static __int64 __fastcall hkCreateMove(void* thisptr, int slot, void* cmd, bool active) {
        // Early return if hook not properly installed
        if (!s_origCreateMove) {
            return 0;
        }

        InterlockedIncrement(&s_createMoveCalls);

        DWORD nowMs = GetTickCount();
        static DWORD s_lastGuaranteedLog = 0;
        bool guaranteed = (nowMs - s_lastGuaranteedLog) >= 2000;
        if (guaranteed) {
            s_lastGuaranteedLog = nowMs;
            char buf[256];
            snprintf(buf, sizeof(buf),
                "[HK GUARANTEED] this=%p slot=%d cmd=%p active=%d confirmed=%d",
                thisptr, slot, cmd, (int)active, s_confirmed ? 1 : 0);
            Log(buf);
        }

        bool sigOk = CheckThis(thisptr) && (slot >= 0 && slot < 64) && CheckCmdReadable(cmd);
        if (sigOk) {
            InterlockedIncrement(&s_sigOkHits);
            if (active) InterlockedIncrement(&s_realHits);
        }

        static DWORD s_lastHkLog = 0;
        bool doLog = (nowMs - s_lastHkLog) >= 1000;
        if (doLog) s_lastHkLog = nowMs;

        if (doLog) {
            char buf[256];
            snprintf(buf, sizeof(buf),
                "[HK ENTER] this=%p slot=%d cmd=%p active=%d sig=%s confirmed=%d",
                thisptr, slot, cmd, (int)active, sigOk ? "OK" : "BAD",
                s_confirmed ? 1 : 0);
            Log(buf);
        }

        // 1. ОРИГИНАЛ — движок обновляет кнопки
        __int64 result = 0;
        if (s_origCreateMove) {
            if (doLog) Log("[HK] -> origCreateMove");
            __try { result = s_origCreateMove(thisptr, slot, cmd, active); }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                InterlockedIncrement(&s_exceptions);
                if (doLog) Log("[HK] origCreateMove EXCEPTION");
            }
            if (doLog) Log("[HK] <- origCreateMove done");
        }
        else {
            if (doLog) Log("[HK] origCreateMove == nullptr (SKIP)");
        }

        // 2. MOVEMENT — ПОСЛЕ оригинала, чтобы перезаписать m_nButtons
        if (s_confirmed && sigOk && cmd) {
            if (doLog) Log("[HK] -> Movement::OnCreateMove (post-orig)");
            __try { Movement::OnCreateMove(cmd); }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                InterlockedIncrement(&s_exceptions);
                if (doLog) Log("[HK] Movement EXCEPTION");
            }
            if (doLog) Log("[HK] <- Movement done");
        }

        // 3. AIMBOT / ANTIAIM / AUTOPEEK — ПОСЛЕ Movement
        if (s_confirmed && sigOk && cmd) {
            if (doLog) Log("[HK] -> Aimbot/AntiAim/AutoPeek (post-movement)");

            __try {
                if (Aimbot::IsActive())
                    Aimbot::OnCreateMove(thisptr, cmd);
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                if (doLog) Log("[HK] Aimbot EXCEPTION");
            }

            __try { AntiAim::OnCreateMove(cmd); }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                if (doLog) Log("[HK] AntiAim EXCEPTION");
            }

            __try { AutoPeek::OnCreateMove(cmd); }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                if (doLog) Log("[HK] AutoPeek EXCEPTION");
            }

            if (doLog) Log("[HK] <- Aimbot/AntiAim/AutoPeek done");
        }

        if (doLog) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[HK DONE] result=0x%llX exceptions=%ld",
                (unsigned long long)result, (long)s_exceptions);
            Log(buf);
        }

        return result;
    }

    static void ResetCheckStats() {
        InterlockedExchange(&s_createMoveCalls, 0); InterlockedExchange(&s_realHits, 0);
        InterlockedExchange(&s_sigOkHits, 0); InterlockedExchange(&s_exceptions, 0);
    }

    static bool InstallHookAt(uintptr_t target, int vtIndex, int prologScore) {
        if (!target || s_hookInstalled || prologScore <= 0) return false;

        MH_STATUS st = MH_CreateHook((LPVOID)target, (LPVOID)hkCreateMove, (LPVOID*)&s_origCreateMove);
        if (st != MH_OK) { s_origCreateMove = nullptr; return false; }
        st = MH_EnableHook((LPVOID)target);
        if (st != MH_OK) { MH_RemoveHook((LPVOID)target); s_origCreateMove = nullptr; return false; }

        s_hookTarget = target; s_hookInstalled = true; s_confirmed = false;
        ResetCheckStats();
        L("[CM] ★ try vt[%d] = 0x%llX — hooked", vtIndex, (unsigned long long)target);
        return true;
    }

    static void Unhook() {
        if (!s_hookInstalled || !s_hookTarget) return;
        MH_DisableHook((LPVOID)s_hookTarget); MH_RemoveHook((LPVOID)s_hookTarget);
        s_origCreateMove = nullptr; s_hookTarget = 0; s_hookInstalled = false; s_confirmed = false;
    }

    static int ValidateCurrentHook(ULONGLONG dtMs, char* reason, size_t reasonCap) {
        LONG calls = InterlockedCompareExchange(&s_createMoveCalls, 0, 0);
        LONG real = InterlockedCompareExchange(&s_realHits, 0, 0);
        LONG sigOk = InterlockedCompareExchange(&s_sigOkHits, 0, 0);

        double hz = (dtMs > 0) ? (calls * 1000.0 / (double)dtMs) : 0.0;
        bool perfectSig = (sigOk >= calls * 0.9 && calls >= 20);
        bool ok = (real > 0) || perfectSig;

        snprintf(reason, reasonCap, "hz=%.1f calls=%ld real=%ld sigOk=%ld perfectSig=%d",
            hz, calls, real, sigOk, perfectSig);
        return ok ? 1 : 0;
    }

    static void DumpVtableOnce() {
        if (s_dumped || !s_vtable) return; s_dumped = true;
        for (int i = 0; i < kMaxVtSlots; ++i) {
            uintptr_t fn = RR<uintptr_t>(s_vtable + (size_t)i * 8, 0);
            if (!fn) continue;
            uint8_t head[kPrologScan] = {};
            if (ReadCode(fn, head, sizeof(head))) {
                int sc = PrologScore(head, sizeof(head));
                if (sc > 0) L("[CM]   vt[%d] score=%d", i, sc);
            }
        }
    }

    static bool PrepareCandidateList() {
        if (!s_vtable) return false;
        if (!s_candIdx) {
            s_candIdx = (int*)calloc(kMaxVtSlots, sizeof(int));
            s_candScore = (int*)calloc(kMaxVtSlots, sizeof(int));
            if (!s_candIdx || !s_candScore) return false;
        }
        s_candCount = 0;
        for (int i = 0; i < kMaxVtSlots; ++i) {
            uintptr_t fn = RR<uintptr_t>(s_vtable + (size_t)i * 8, 0);
            if (!fn) continue;
            uint8_t head[kPrologScan] = {};
            if (!ReadCode(fn, head, sizeof(head))) continue;
            int sc = PrologScore(head, sizeof(head));
            if (sc <= 0) continue;
            s_candIdx[s_candCount] = i; s_candScore[s_candCount] = sc; s_candCount++;
        }
        s_candCursor = 0; return true;
    }

    static bool TryNextCandidate() {
        if (!s_vtable || s_scanDone) return false;
        if (s_candCount == 0 || s_candCursor >= s_candCount) { s_scanDone = true; return false; }
        while (s_candCursor < s_candCount) {
            int vt = s_candIdx[s_candCursor]; int sc = s_candScore[s_candCursor]; s_candCursor++;
            uintptr_t fn = RR<uintptr_t>(s_vtable + (size_t)vt * 8, 0);
            if (!fn) continue;
            if (!InstallHookAt(fn, vt, sc)) continue;
            s_pendingSince = GetTickCount64(); s_pendingVt = vt;
            return true;
        }
        return false;
    }

    void Tick() {
        if (s_scanDone && s_hookInstalled && s_confirmed) return;
        if (!s_vtable) {
            uintptr_t c = ClientBase(); if (!c) return;
            uintptr_t input = c + off::dwCSGOInput;
            s_inputPtr = input; s_vtable = RR<uintptr_t>(input, 0);
            if (!s_vtable) return;
            DumpVtableOnce(); PrepareCandidateList();
        }
        if (s_scanDone) return;
        if (!s_hookInstalled) { TryNextCandidate(); return; }
        ULONGLONG dt = GetTickCount64() - s_pendingSince;
        if (dt < kHitTimeout) return;

        char reason[512] = { 0 };
        int verdict = ValidateCurrentHook(dt, reason, sizeof(reason));
        if (verdict == 1) {
            L("[CM] ✓✓ vt[%d]=0x%llX ПОДТВЕРЖДЁН: %s", s_pendingVt, (unsigned long long)s_hookTarget, reason);
            s_confirmed = true; s_scanDone = true; s_pendingSince = 0; s_pendingVt = -1; return;
        }
        L("[CM] vt[%d]=0x%llX отклонён: %s", s_pendingVt, (unsigned long long)s_hookTarget, reason);
        Unhook(); s_pendingVt = -1; s_pendingSince = 0; TryNextCandidate();
    }

    //void PostPresentTick() {
    //    if (!s_confirmed) return;
    //    __try { AntiAim::PostTick(); }
    //    __except (EXCEPTION_EXECUTE_HANDLER) {}
    //}

    bool Init() {
        s_initialized = true; s_scanDone = false; s_dumped = false;
        s_pendingVt = -1; s_pendingSince = 0; s_candCount = 0; s_candCursor = 0;
        s_confirmed = false; ResetCheckStats();

        // Wait for client.dll to be loaded
        uintptr_t c = 0;
        for (int tries = 0; !c && tries < 100; ++tries) {
            c = (uintptr_t)GetModuleHandleA("client.dll");
            if (!c) Sleep(100);
        }
        if (!c) {
            L("[CM] client.dll not loaded, init deferred");
            return true; // Will retry on Tick()
        }

        uintptr_t input = c + off::dwCSGOInput; s_inputPtr = input; s_vtable = RR<uintptr_t>(input, 0);
        if (s_vtable) { DumpVtableOnce(); PrepareCandidateList(); }
        return true;
    }

    void Shutdown() {
        if (!s_initialized) return;
        Unhook();
        if (s_candIdx) { free(s_candIdx);   s_candIdx = nullptr; }
        if (s_candScore) { free(s_candScore); s_candScore = nullptr; }
        s_candCount = 0; s_candCursor = 0; s_initialized = false;
    }

    bool IsInitialized() { return s_initialized; }
    void DumpCreateMoveInfo() {}
    void SetDesiredAngles(float, float) {}
    void SetDesiredAnglesEx(float, float, bool) {}
    void SetSilentAngles(bool) {}
    bool IsSilentMode() { return false; }
    bool HasDesiredAngles() { return false; }
    void ClearDesiredAngles() {}
    void MarkAnglesApplied() {}
    void ApplyAnglesToCmd(void*) {}
    void* GetCurrentUserCmd() { return nullptr; }
    int  GetCurrentTick() { return 0; }
    int  GetLastTick() { return 0; }
    void SetChoked(bool) {}
    bool IsChoked() { return false; }
    void WantAttack(bool) {}
    void WantShoot(bool) {}
    void WantJump(bool) {}
    void WantScope(bool) {}
    void WantStop(bool) {}
}