#pragma once
#include <cstdint>

namespace AutoPeek {
    void Init();
    void Tick();
    void PostThink();
    void Render();
    void Reset();
    bool IsActive();
    bool GetPeekPos(float& x, float& y, float& z);
    const char* GetStateStr();
    void OnCreateMove(void* pCmd);
}