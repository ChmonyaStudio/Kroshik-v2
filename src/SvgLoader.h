// SvgLoader.h
#pragma once
#include <d3d11.h>
#include "imgui/imgui.h"

namespace SvgLoader {
    ImTextureID LoadSvg(const char* filename, int width, int height);
    void Shutdown();
}