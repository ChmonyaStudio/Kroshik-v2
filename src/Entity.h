// Entity.h
#pragma once

#include "Windows.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Address.h"
#include "Vector.h"
#include "imgui/imgui.h"

#include <string>
#include <cstdint>

enum BoneIndex : int32_t {
    bone_pelvis = 0, bone_spine_0 = 1, bone_spine_1 = 2, bone_spine_2 = 3,
    bone_spine_3 = 4, bone_neck = 5, bone_head = 6,
    bone_arm_upper_L = 8, bone_arm_lower_L = 9, bone_hand_L = 10,
    bone_arm_upper_R = 13, bone_arm_lower_R = 14, bone_hand_R = 15,
    bone_leg_upper_L = 22, bone_leg_lower_L = 23, bone_ankle_L = 24,
    bone_leg_upper_R = 25, bone_leg_lower_R = 26, bone_ankle_R = 27,
};

struct BoneJoint { Vector3 pos{}; float scale = 0.f; float rotation[4] = { 0,0,0,1 }; };

class Player {
public:
    intptr_t    control = 0;
    intptr_t    pawn = 0;
    int         health = 0;
    int         team = 0;
    Vector3     pos{};
    std::string name;
};

// optional: call once per Present from ESP to refresh bone/model caches
void Entity_NotifyFrame();

namespace Get {
    intptr_t PlayerPawnAddress(intptr_t controller);

    bool     PawnAlive(intptr_t pawn);
    bool     PlayerAlive(intptr_t pawn);
    int      PlayerTeam(intptr_t pawn);
    int      PlayerHealth(intptr_t pawn);
    int      PlayerArmor(intptr_t pawn);

    Vector3  PlayerPos(intptr_t pawn);
    Vector3  PlayerEyePos(intptr_t pawn);
    Vector3  PlayerHeadPos(intptr_t pawn); // eye-based, no bones

    Vector3  BonePos(intptr_t pawn, int32_t boneIndex);
    bool     BonePosEx(intptr_t pawn, int32_t boneIndex, Vector3& out);
    int      BonePositions(intptr_t pawn, const int32_t* indices, Vector3* out, int count);

    bool     IsDormant(intptr_t pawn);
    bool     IsVisible(intptr_t pawn, int localSlot);

    std::string PlayerName(intptr_t controller);

    Vector3  WindowSize();
    Vector3  LastCameraPos(intptr_t pawn);

    uintptr_t GetBoneArray(intptr_t pawn, int& outNumBones);

    bool     IsLocalSpectating(intptr_t localPawn, intptr_t localController);
    Vector3  SpectatedPos(intptr_t localController);
}

namespace Set {
    void RadarHack(intptr_t pawn);
    void GlowHack(intptr_t pawn, uint32_t rgbaOverride, int glowType = 2, int range = 0);
    void GlowDisable(intptr_t pawn);
}
