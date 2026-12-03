// NadeHelper.h
#pragma once
#include "Vector.h"
#include <cstdint>

namespace NadeHelper {
    void Init();
    void Run();
    void Render();
    void Shutdown();

    void RenderMenu();

    const char* GetCurrentMapName();
    int         GetLineupCount();
    int         GetActiveLineupIndex();

    // ★ NEW: настройки траектории
    void SetTrajectoryEnabled(bool on);
    bool IsTrajectoryEnabled();
    void SetThrowStrength(float s);   // 0..1
    float GetThrowStrength();
}