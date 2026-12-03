// MenuPerf.h — Kroshik v3 · Performance overlay
#pragma once
#include "imgui/imgui.h"

namespace Menu {
namespace Perf {

    void Tick();       // вызывать каждый кадр (до рендера)
    void Render();     // рисует бейдж (в футере)
    float GetFPS();
    float GetFrameMs();

} // namespace Perf
} // namespace Menu