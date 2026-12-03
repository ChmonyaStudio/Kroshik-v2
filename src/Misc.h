// Misc.h
#pragma once
#include <Windows.h>
#include <cstdint>
#include <string>
#include "imgui/imgui.h"

class Misc {

public:
    // ★ Auto-Ez — должны быть public, чтобы их вызывали из Aimbot и Menu
    static void LoadAutoEzTemplates();
    static void TriggerAutoEz(
    const std::string& enemyNick,
    int enemyHpBefore,
    const std::string& enemyWeapon,
    int myHp,
    bool isHeadshot,
    const std::string& myWeapon);
    static void Init();
    static void RunWorld();
    static void RunPresent();

    // ★ Kill Effect particles (Minecraft Kill FX Pack)
    static void ProcessKillEffect();
    static void PlayKillSound();
    static void SpawnKillEffect(ImVec2 pos);   // луч + взрыв
    static void SpawnHitEffect(ImVec2 pos);    // крылья/нимб
    static void SpawnTotemEffect(ImVec2 pos);  // золото-зелёный взрыв + XP bar
    static void SpawnCritEffect(ImVec2 pos);   // звёздочки
    static void UpdateKillEffects(float dt);
    static void SpawnMoggedEffect(ImVec2 pos, int combo);
    static void ProcessAutoEzQueue();  // уже есть
    static void ProcessChatSpammer();  // новый;


    static uintptr_t client;
    static uintptr_t localPawn;
    static uintptr_t entityList;
    static uintptr_t localController;

    struct ChatSpammerCfg {
        bool        enabled = false;
        int         target = 0;
        int         delayMs = 1500;
        bool        random = false;
        std::string messages;
    };
    static ChatSpammerCfg g_chat;
    static void ChatSpammerInit();
    static void ChatSpammerRun();
    static void SendChatMessage(const std::string& text, int target);

    struct BombInfo {
        bool  valid = false;
        bool  ticking = false;
        bool  defused = false;
        bool  beingDefused = false;
        int   site = -1;
        float timeLeft = 0.f;
        float timerLen = 40.f;
        float defuseLeft = 0.f;
        float defuseLen = 10.f;
        char  defuserName[64] = {};
    };
    static BombInfo ReadBombInfo();
    static void     RenderBombHud();

    static void ApplyCustomSky();
    static void ApplyNicknameTypewriter();
    static void ApplyRandomNickname();

    static long GetLastWorldStep();

private:
    static void UpdateLocalPawn();
    static void RunWorldGuarded();

    static void ApplyAntiFlash();
    static void ApplyNoRecoil();
    static void ApplyNoSmoke();
    static void ApplyNoSmokeWorld();
    static void ApplyNoDecals();
    static void ApplyNoSky();
    static void ApplyFog();
    static void ApplySkyboxTint();
    static void ApplyFullbright();
    static void ApplyThirdPerson();
    static void ApplyWeaponMods();

    static void ApplyChatSpammer();

    static uintptr_t GetInput();

    static int lastKillCount;
    static int logFrame;
};

namespace MiscFx {
    struct Particle {
        ImVec2 pos, vel;
        ImU32 color;
        float life, maxLife, size;
        int type; // 0 = hit (крылья), 1 = kill (луч), 2 = totem (взрыв), 3 = crit (звезда)
        bool   glow = false;
    };

    void SpawnHit(ImVec2 pos);
    void SpawnKill(ImVec2 pos);
    void SpawnTotem(ImVec2 pos);
    void SpawnCrit(ImVec2 pos);
    void UpdateRender(float dt);
    void DrawXPBar(float progress); // 0..1
}
// ★ LocalChat — отдельно, НЕ внутри MiscFx
namespace LocalChat {
    void Log(const std::string& text, ImU32 color, float lifetime);
    void Draw();
}