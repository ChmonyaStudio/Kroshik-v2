// Aimbot.h — v65
#pragma once
#include "Vector.h"
#include <cstdint>

namespace Aimbot {

    enum Mode : int {
        MODE_LEGIT = 0,
        MODE_RAGE = 1,
    };

    struct Target {
        uintptr_t pawn = 0;
        int       health = 0;
        int       team = 0;
        Vector3   aimPoint{};
        Vector3   eyePos{};
        int       hitbox = 0;
        float     fovDistance = 0.f;
        float     worldDistance = 0.f;
        bool      valid = false;
    };

    void Init();
    void Shutdown();
    void OnCreateMove(void* csgoInput, void* pCmd);
    void OnRender();
    void Tick();

    void   ForceRelease();
    bool   HasTarget();
    Target GetCurrentTarget();
    bool   IsTraceReady();
    void   ApplyToCmd(void* pCmd);
    bool   IsActive();
}
