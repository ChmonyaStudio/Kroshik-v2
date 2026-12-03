#pragma once
#include <Windows.h>

namespace Splash {
    void Start();
    bool Render(float w, float h);
    bool IsActive();
    void Skip();
    void Shutdown();
}