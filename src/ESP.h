// ESP.h — Kroshik v28
#pragma once
#include "imgui/imgui.h"
#include "Vector.h"
#include <cstdint>

namespace ESP {
    void Render();
    void ForceRedetect();
    void SpoofAllSpotted();

    int       GetPlayerCount();
    uintptr_t GetPlayerPawn(int i);
    uintptr_t GetPlayerController(int i);
    bool      GetPlayerVisible(int i);
    uint8_t   GetPlayerTeam(int i);
    int       GetLocalTeam();
    int       GetLocalSlot();
    uintptr_t GetEntityListAddr();
    Vector3   GetPlayerHead(int i);
    Vector3   GetLocalEye();
    float     GetLocalPitch();
    float     GetLocalYaw();
    bool      IsPlayerVisibleByTrace(int i);

    void SetAvatarTexture(uint64_t steamID, ImTextureID tex);
    void ClearAvatarTextures();
}
