// Cheat.h
#pragma once

namespace Cheat {
    void Init();   // один раз при старте (MainThread)
    void Run();    // каждый кадр из MainThread — БЕЗ ImGui
}