#pragma once
#include <cstdint>

namespace CreateMoveHook {

    bool Init();
    void Shutdown();
    bool IsInitialized();

    void WantAttack(bool shoot);
    void WantJump(bool jump);
    void WantScope(bool scope);
    void WantStop(bool stop);
    void WantShoot(bool shoot);

    void Tick();

    // ★ НОВОЕ: вызывать из hkPresent после Tick()
    void PostPresentTick();

    // ─── Angles API ───
    void  SetDesiredAngles(float pitch, float yaw);
    void  SetDesiredAnglesEx(float pitch, float yaw, bool silent);
    bool  HasDesiredAngles();
    void  ClearDesiredAngles();
    void  ApplyAnglesToCmd(void* pCmd);
    void  SetSilentAngles(bool enable);
    bool  IsSilentMode();
    void* GetCurrentUserCmd();
    void  MarkAnglesApplied();

    // ─── Tick info ───
    int  GetCurrentTick();
    int  GetLastTick();
    void SetChoked(bool choke);
    bool IsChoked();

    // ─── Debug ───
    void DumpCreateMoveInfo();

    // ─── Feature flags ───
    extern bool g_bhop;
    extern bool g_autostrafe;
    extern bool g_edge_jump;
    extern bool g_silent_aim;
}