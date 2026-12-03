// TextureLoader.h
#pragma once
#include <d3d11.h>
#include "imgui/imgui.h"

namespace TextureLoader
{
    bool LoadTextureFromFile(const char* filename, ID3D11ShaderResourceView** out_srv, int* out_width, int* out_height);
    ImTextureID LoadTexture(const char* filename);
}