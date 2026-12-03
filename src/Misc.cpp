// ================================================================
//  Misc.cpp — v21 (AutoPeek + ChatSpammer + NetName)
// ================================================================
#define NOMINMAX
#include <Windows.h>
#include "Misc.h"
#include "Menu.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Assets.h"
#include "Vector.h"
#include "ESP.h"
#include "NetName.h"
#include "AutoPeek.h"
#include "imgui/imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <random>
#include <mmsystem.h>
#include <psapi.h>
#include <sstream>
#include <fstream>
#include <thread>
#include <chrono>
#include <mutex>
#include "ThirdPerson.h"

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "psapi.lib")

namespace LocalChat {
    void Log(const std::string& text, ImU32 color, float lifetime);
    void Draw();
}

extern void Log(const char* text);
// ================================================================
//  LOG HELPER (с varargs)
// ================================================================
static void MLOG(const char* fmt, ...) {
    char buf[512];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Log(buf);
}
extern "C" void NetNameApply(const char* name);

using namespace OffsetsEx;
namespace off = cs2_dumper::offsets::client_dll;

// ================================================================
//  STATIC STATE
// ================================================================
uintptr_t Misc::client = 0;
uintptr_t Misc::localPawn = 0;
uintptr_t Misc::entityList = 0;
uintptr_t Misc::localController = 0;

int Misc::lastKillCount = 0;
int Misc::logFrame = 0;

Misc::ChatSpammerCfg Misc::g_chat;

static volatile LONG s_worldStep = 0;
long Misc::GetLastWorldStep() { return s_worldStep; }

// ★ AutoPeek: отдельные переменные (не конфликтуют с другими модулями)
static int   s_lastRoundNumber_ap = -1;
static bool  s_wasAlive_ap = true;

// ★ Chat spammer state
static DWORD        s_lastChatSend = 0;
static size_t       s_chatMsgIndex = 0;
static std::mt19937 s_chatRng{ std::random_device{}() };

// ================================================================
//  SAFE READ / WRITE
// ================================================================
template <typename T>
static T SR(uintptr_t addr, T def = T{}) {
    if (!addr) return def;
    __try { return *reinterpret_cast<T*>(addr); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return def; }
}

template <typename T>
static bool SW(uintptr_t addr, T val) {
    if (!addr) return false;
    __try { *reinterpret_cast<T*>(addr) = val; return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static bool SF32(uintptr_t a, float v) { return SW<float>(a, v); }
static bool SI32(uintptr_t a, int v) { return SW<int>(a, v); }
static bool SU8(uintptr_t a, uint8_t v) { return SW<uint8_t>(a, v); }
static bool SBool(uintptr_t a, bool v) { return SW<bool>(a, v); }

static float     SRF32(uintptr_t a, float d = 0.f) { return SR<float>(a, d); }
static int       SRI32(uintptr_t a, int d = 0) { return SR<int>(a, d); }
static uint8_t   SRU8(uintptr_t a, uint8_t d = 0) { return SR<uint8_t>(a, d); }
static bool      SRBool(uintptr_t a, bool d = false) { return SR<bool>(a, d); }
static uintptr_t SRPtr(uintptr_t a, uintptr_t d = 0) { return SR<uintptr_t>(a, d); }

static bool IsHeapPtr(uintptr_t p) {
    if (p < 0x10000) return false;
    if (p > 0x00007FFFFFFFFFFFULL) return false;
    return true;
}

static uintptr_t GetFreshEntityList() {
    if (!Misc::client) return 0;
    uintptr_t el = SRPtr(Misc::client + off::dwEntityList, 0);
    return IsHeapPtr(el) ? el : 0;
}

// ================================================================
//  CCSGOInput
// ================================================================
uintptr_t Misc::GetInput() {
    if (!client) return 0;
    uintptr_t input = SRPtr(client + off::dwCSGOInput, 0);
    return IsHeapPtr(input) ? input : 0;
}

// ================================================================
//  C-HELPERS
// ================================================================
#pragma optimize("", off)

static __declspec(noinline)
bool SafeCopyName(char* dst, size_t dstSize, const char* src) {
    __try {
        strncpy_s(dst, dstSize, src, _TRUNCATE);
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        if (dstSize > 0) dst[0] = 0;
        return false;
    }
}

static __declspec(noinline)
bool SafeReadPlayerName(uintptr_t controller, char* out, size_t outSize) {
    if (!controller || !out || outSize == 0) return false;
    out[0] = 0;
    __try {
        char* buf = *reinterpret_cast<char**>(
            controller + OffsetsEx::PlayerController::m_sSanitizedPlayerName);
        if (!buf || !buf[0]) return false;
        size_t i = 0;
        while (i < outSize - 1 && buf[i]) {
            out[i] = buf[i];
            i++;
        }
        out[i] = 0;
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        out[0] = 0;
        return false;
    }
}

static __declspec(noinline)
bool SafeWritePlayerName(uintptr_t controller, const char* name) {
    if (!controller || !name) return false;
    __try {
        char* buf = *reinterpret_cast<char**>(
            controller + OffsetsEx::PlayerController::m_sSanitizedPlayerName);
        if (!buf) return false;
        size_t n = strlen(name);
        if (n > 32) n = 32;
        memcpy(buf, name, n);
        buf[n] = 0;
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

#pragma optimize("", on)

// ================================================================
//  Init
// ================================================================
void Misc::Init() {
    client = reinterpret_cast<uintptr_t>(GetModuleHandleA("client.dll"));
    if (!client) { Log("[Misc] FAIL: no client.dll"); return; }

    char buf[256];
    snprintf(buf, sizeof(buf), "[Misc] client=0x%llX", (unsigned long long)client);
    Log(buf);

    lastKillCount = -1;
    logFrame = 0;
    s_lastRoundNumber_ap = -1;
    s_wasAlive_ap = true;

    ChatSpammerInit();
    NetName::Init();
    AutoPeek::Init();

    Log("[Misc] Init done");
}

// ================================================================
//  UpdateLocalPawn
// ================================================================
void Misc::UpdateLocalPawn() {
    if (!client) return;

    localPawn = SRPtr(client + off::dwLocalPlayerPawn, 0);
    entityList = SRPtr(client + off::dwEntityList, 0);
    localController = SRPtr(client + off::dwLocalPlayerController, 0);

    if (!IsHeapPtr(localPawn))       localPawn = 0;
    if (!IsHeapPtr(entityList))      entityList = 0;
    if (!IsHeapPtr(localController)) localController = 0;
}

// ================================================================
//  ResolveHandle
// ================================================================
static uintptr_t ResolveHandle(uintptr_t listBase, uint32_t handle) {
    if (!IsHeapPtr(listBase) || !handle) return 0;
    int idx = handle & 0x7FFF;
    int chunkIdx = idx / EntityList::IDENT_PER_CHUNK;
    int inChunk = idx % EntityList::IDENT_PER_CHUNK;
    if (chunkIdx < 0 || chunkIdx >= EntityList::MAX_CHUNKS) return 0;
    uintptr_t chunk = SRPtr(listBase + EntityList::LIST_OFFSET + 8 * chunkIdx, 0);
    if (!IsHeapPtr(chunk)) return 0;
    uintptr_t ent = SRPtr(chunk + EntityList::IDENTITY_SIZE * inChunk, 0);
    return IsHeapPtr(ent) ? ent : 0;
}

// ================================================================
//  Anti-Flash
// ================================================================
void Misc::ApplyAntiFlash() {
    if (!Menu::World::NoFlash) return;
    if (!IsHeapPtr(localPawn)) return;
    SF32(localPawn + States::m_flFlashBangTime, 0.0f);
    SF32(localPawn + Flash::m_flFlashScreenshotAlpha, 0.0f);
    SF32(localPawn + Flash::m_flFlashOverlayAlpha, 0.0f);
    SF32(localPawn + Flash::m_flFlashMaxAlpha, 0.0f);
    SF32(localPawn + States::m_flFlashDuration, 0.0f);
}

// ================================================================
//  Third Person (via CViewRender hook)
// ================================================================
void Misc::ApplyThirdPerson() {
    // Вся логика теперь в ThirdPerson.cpp (хук CViewRender::RenderView)
    // Здесь только вызываем Run(), чтобы обновить дистанцию/включение
    ThirdPerson::Run();
}

// ================================================================
//  NoRecoil
// ================================================================
void Misc::ApplyNoRecoil() {
    if (!Menu::World::NoRecoil) return;
    if (!IsHeapPtr(localPawn)) return;

    uintptr_t aimPunch = SRPtr(localPawn + CSPlayerPawn::m_pAimPunchServices, 0);
    if (!IsHeapPtr(aimPunch)) return;

    // Обнуляем оба угла
    SF32(aimPunch + AimPunchServices::m_predictableBaseAngle + 0, 0.f);
    SF32(aimPunch + AimPunchServices::m_predictableBaseAngle + 4, 0.f);
    SF32(aimPunch + AimPunchServices::m_predictableBaseAngle + 8, 0.f);

    SF32(aimPunch + AimPunchServices::m_unpredictableBaseAngle + 0, 0.f);
    SF32(aimPunch + AimPunchServices::m_unpredictableBaseAngle + 4, 0.f);
    SF32(aimPunch + AimPunchServices::m_unpredictableBaseAngle + 8, 0.f);
}

// ================================================================
//  Fog
// ================================================================
static uintptr_t GetFogPtr() {
    if (!IsHeapPtr(Misc::localPawn)) return 0;
    uintptr_t camSvc = SRPtr(Misc::localPawn + BasePlayerPawn::m_pCameraServices, 0);
    if (!IsHeapPtr(camSvc)) return 0;
    return camSvc + 0x148;
}

void Misc::ApplyFog() {
    if (!Menu::World::CustomFog) return;
    if (!IsHeapPtr(localPawn)) return;
    uintptr_t fog = GetFogPtr();
    if (!IsHeapPtr(fog)) return;
    uint8_t r = (uint8_t)(Menu::World::FogR * 255.f);
    uint8_t g = (uint8_t)(Menu::World::FogG * 255.f);
    uint8_t b = (uint8_t)(Menu::World::FogB * 255.f);
    uint32_t color = ((uint32_t)0xFF << 24) | ((uint32_t)b << 16)
        | ((uint32_t)g << 8) | (uint32_t)r;
    SW<uint32_t>(fog + 0x14, color);
    SW<uint32_t>(fog + 0x18, color);
    SF32(fog + 0x24, Menu::World::FogStart);
    SF32(fog + 0x28, Menu::World::FogEnd);
    SF32(fog + 0x30, Menu::World::FogDensity);
    SBool(fog + 0x64, true);
}

// ================================================================
//  NoSmoke (local)
// ================================================================
void Misc::ApplyNoSmoke() {
    if (!Menu::World::NoSmoke) return;
    if (!IsHeapPtr(localPawn)) return;
    SF32(localPawn + CSPlayerPawnBase::m_flLastSmokeOverlayAlpha, 0.0f);
    SF32(localPawn + CSPlayerPawnBase::m_flLastSmokeAge, 0.0f);
}

// ================================================================
//  NoSmoke (world)
// ================================================================
void Misc::ApplyNoSmokeWorld() {
    if (!Menu::World::NoSmoke) return;
    uintptr_t el = GetFreshEntityList();
    if (!IsHeapPtr(el)) return;
    using namespace OffsetsEx::SmokeGrenadeProjectile;
    uintptr_t listAddr = el + EntityList::LIST_OFFSET;
    for (int ci = 0; ci < EntityList::MAX_CHUNKS; ci++) {
        uintptr_t chunk = SRPtr(listAddr + 8 * ci, 0);
        if (!IsHeapPtr(chunk)) continue;
        for (int j = 0; j < EntityList::IDENT_PER_CHUNK; j++) {
            uintptr_t identity = chunk + EntityList::IDENTITY_SIZE * j;
            uintptr_t ent = SRPtr(identity, 0);
            if (!IsHeapPtr(ent)) continue;

            uint8_t didCheck = SRU8(ent + m_bDidSmokeEffect, 0xFF);
            if (didCheck > 1) continue;
            uint8_t spawnedCheck = SRU8(ent + m_bSmokeEffectSpawned, 0xFF);
            if (spawnedCheck > 1) continue;

            float dx = SRF32(ent + m_vSmokeDetonationPos + 0x0, 0.f);
            float dy = SRF32(ent + m_vSmokeDetonationPos + 0x4, 0.f);
            float dz = SRF32(ent + m_vSmokeDetonationPos + 0x8, 0.f);
            if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz))
                continue;
            if (fabsf(dx) > 1e5f || fabsf(dy) > 1e5f || fabsf(dz) > 1e5f) continue;

            int tickBegin = SRI32(ent + m_nSmokeEffectTickBegin, -1);
            if (tickBegin < 0 || tickBegin > 100000000) continue;
            int voxelSize = SRI32(ent + m_nVoxelFrameDataSize, -1);
            if (voxelSize < 0 || voxelSize > 1000000) continue;

            SU8(ent + m_bDidSmokeEffect, 0);
            SU8(ent + m_bSmokeEffectSpawned, 0);
            SI32(ent + m_nSmokeEffectTickBegin, 0);
            SI32(ent + m_nVoxelFrameDataSize, 0);
        }
    }
}

// ================================================================
//  NoDecals
// ================================================================
void Misc::ApplyNoDecals() {
    if (!Menu::World::NoDecals) return;
    uintptr_t el = GetFreshEntityList();
    if (!IsHeapPtr(el)) return;
    using namespace OffsetsEx::PlayerSprayDecal;
    uintptr_t listAddr = el + EntityList::LIST_OFFSET;
    for (int ci = 0; ci < EntityList::MAX_CHUNKS; ci++) {
        uintptr_t chunk = SRPtr(listAddr + 8 * ci, 0);
        if (!IsHeapPtr(chunk)) continue;
        for (int j = 0; j < EntityList::IDENT_PER_CHUNK; j++) {
            uintptr_t identity = chunk + EntityList::IDENTITY_SIZE * j;
            uintptr_t ent = SRPtr(identity, 0);
            if (!IsHeapPtr(ent)) continue;
            int uid = SRI32(ent + m_nUniqueID, -1);
            if (uid <= 0 || uid > 100000) continue;
            float ctime = SRF32(ent + m_flCreationTime, -1.f);
            if (!std::isfinite(ctime)) continue;
            if (ctime < 0.001f || ctime > 100000.f) continue;
            uint32_t acc = SR<uint32_t>(ent + m_unAccountID, 0);
            if (acc == 0 || acc == 0xFFFFFFFF) continue;
            SI32(ent + m_nUniqueID, 0);
            SF32(ent + m_flCreationTime, -1.f);
        }
    }
}

// ================================================================
//  NoSky
// ================================================================
void Misc::ApplyNoSky() {
    if (!Menu::World::NoSky) return;
    uintptr_t el = GetFreshEntityList();
    if (!IsHeapPtr(el)) return;
    using namespace OffsetsEx::EnvSky;
    uintptr_t listAddr = el + EntityList::LIST_OFFSET;
    for (int ci = 0; ci < EntityList::MAX_CHUNKS; ci++) {
        uintptr_t chunk = SRPtr(listAddr + 8 * ci, 0);
        if (!IsHeapPtr(chunk)) continue;
        for (int j = 0; j < EntityList::IDENT_PER_CHUNK; j++) {
            uintptr_t identity = chunk + EntityList::IDENTITY_SIZE * j;
            uintptr_t ent = SRPtr(identity, 0);
            if (!IsHeapPtr(ent)) continue;
            uintptr_t mat = SRPtr(ent + m_hSkyMaterial, 0);
            if (!IsHeapPtr(mat)) continue;
            uintptr_t mat2 = SRPtr(ent + m_hSkyMaterialLightOnly, 0);
            if (!IsHeapPtr(mat2)) continue;
            uint8_t enabled = SRU8(ent + m_bEnabled, 0xFF);
            if (enabled > 1) continue;
            uint8_t startDisabled = SRU8(ent + m_bStartDisabled, 0xFF);
            if (startDisabled > 1) continue;
            float bright = SRF32(ent + m_flBrightnessScale, -1.f);
            if (!std::isfinite(bright)) continue;
            if (bright < 0.f || bright > 1000.f) continue;
            SU8(ent + m_bEnabled, 0);
            return;
        }
    }
}

// ================================================================
//  Skybox Tint
// ================================================================
void Misc::ApplySkyboxTint() {
    if (!Menu::World::SkyboxChanger && !Menu::World::SkyboxTint) return;
    uintptr_t el = GetFreshEntityList();
    if (!IsHeapPtr(el)) return;
    using namespace OffsetsEx::EnvSky;
    uintptr_t listAddr = el + EntityList::LIST_OFFSET;
    for (int ci = 0; ci < EntityList::MAX_CHUNKS; ci++) {
        uintptr_t chunk = SRPtr(listAddr + 8 * ci, 0);
        if (!IsHeapPtr(chunk)) continue;
        for (int j = 0; j < EntityList::IDENT_PER_CHUNK; j++) {
            uintptr_t identity = chunk + EntityList::IDENTITY_SIZE * j;
            uintptr_t ent = SRPtr(identity, 0);
            if (!IsHeapPtr(ent)) continue;
            uintptr_t mat = SRPtr(ent + m_hSkyMaterial, 0);
            if (!IsHeapPtr(mat)) continue;
            uintptr_t mat2 = SRPtr(ent + m_hSkyMaterialLightOnly, 0);
            if (!IsHeapPtr(mat2)) continue;
            uint8_t enabled = SRU8(ent + m_bEnabled, 0xFF);
            if (enabled > 1) continue;

            float* c = Menu::World::SkyboxTintColor;
            uint8_t r = (uint8_t)(c[0] * 255.f);
            uint8_t g = (uint8_t)(c[1] * 255.f);
            uint8_t b = (uint8_t)(c[2] * 255.f);
            uint32_t newColor = ((uint32_t)0xFF << 24) | ((uint32_t)b << 16)
                | ((uint32_t)g << 8) | (uint32_t)r;
            SW<uint32_t>(ent + m_vTintColor, newColor);
            return;
        }
    }
}

// ================================================================
//  Fullbright
// ================================================================
void Misc::ApplyFullbright() {
    if (!Menu::World::FullBright) return;
    uintptr_t el = GetFreshEntityList();
    if (!IsHeapPtr(el)) return;
    uintptr_t listAddr = el + EntityList::LIST_OFFSET;
    for (int ci = 0; ci < EntityList::MAX_CHUNKS; ci++) {
        uintptr_t chunk = SRPtr(listAddr + 8 * ci, 0);
        if (!IsHeapPtr(chunk)) continue;
        for (int j = 0; j < EntityList::IDENT_PER_CHUNK; j++) {
            uintptr_t identity = chunk + EntityList::IDENTITY_SIZE * j;
            uintptr_t ent = SRPtr(identity, 0);
            if (!IsHeapPtr(ent)) continue;
            float expMin = SRF32(ent + 0x600, -9999.f);
            float expMax = SRF32(ent + 0x604, -9999.f);
            if (!std::isfinite(expMin) || !std::isfinite(expMax)) continue;
            if (expMin < -50.f || expMin > 50.f) continue;
            if (expMax < -50.f || expMax > 50.f) continue;
            if (expMin >= expMax) continue;
            SF32(ent + 0x600, Menu::World::FullBrightAmount);
            SF32(ent + 0x604, Menu::World::FullBrightAmount);
            return;
        }
    }
}

// ================================================================
//  WeaponMods
// ================================================================
void Misc::ApplyWeaponMods() {
    if (!IsHeapPtr(localPawn)) return;

    bool wantNoSpread = Menu::Misc::NoSpread;
    bool wantReload = Menu::Misc::InstantReload;
    bool wantSwitch = Menu::Misc::FastSwitch;
    bool wantRecoil = Menu::World::NoRecoil;

    if (!wantNoSpread && !wantReload && !wantSwitch && !wantRecoil)
        return;

    uintptr_t el = GetFreshEntityList();
    if (!IsHeapPtr(el)) return;

    uintptr_t ws = SRPtr(localPawn + BasePlayerPawn::m_pWeaponServices, 0);
    if (!IsHeapPtr(ws)) return;

    uint32_t hW = SR<uint32_t>(ws + PlayerWeaponServices::m_hActiveWeapon, 0);
    if (!hW || hW == 0xFFFFFFFF) return;

    uintptr_t w = ResolveHandle(el, hW & 0x7FFF);
    if (!IsHeapPtr(w)) return;

    using namespace OffsetsEx::WeaponMods;

    // NoRecoil (дублируем здесь на всякий случай)
    if (wantRecoil) {
        uintptr_t aimPunch = SRPtr(localPawn + CSPlayerPawn::m_pAimPunchServices, 0);
        if (IsHeapPtr(aimPunch)) {
            SF32(aimPunch + AimPunchServices::m_predictableBaseAngle + 0, 0.f);
            SF32(aimPunch + AimPunchServices::m_predictableBaseAngle + 4, 0.f);
            SF32(aimPunch + AimPunchServices::m_unpredictableBaseAngle + 0, 0.f);
            SF32(aimPunch + AimPunchServices::m_unpredictableBaseAngle + 4, 0.f);
        }
    }

    // NoSpread
    if (wantNoSpread) {
        SF32(w + m_fAccuracyPenalty, 0.f);
        SF32(w + m_flTurningInaccuracyDelta, 0.f);
        SF32(w + m_flTurningInaccuracy, 0.f);
    }

    // Instant Reload
    static bool s_reloadDone = false;
    if (wantReload) {
        bool inReload = SRBool(w + m_bInReload, false);
        if (inReload && !s_reloadDone) {
            SF32(w + m_flWeaponActionPlaybackRate, 8.0f);
            SBool(w + m_bInReload, false);
            SI32(w + m_nNextPrimaryAttackTick, 0);
            SF32(w + m_flNextPrimaryAttackTickRatio, 0.f);
            s_reloadDone = true;
        }
        if (!inReload)
            s_reloadDone = false;
    }

    // Fast Switch
    if (wantSwitch) {
        bool hauled = SRBool(w + m_bIsHauledBack, false);
        if (hauled) {
            SBool(w + m_bIsHauledBack, false);
            SF32(w + m_flWeaponActionPlaybackRate, 20.0f);
            SI32(w + m_nNextPrimaryAttackTick, 0);
            SF32(w + m_flNextPrimaryAttackTickRatio, 0.f);
        }
    }
}

// ================================================================
//  Kill FX System — TikTok/YouTube Edit Style + Slow-mo Kill Cam
// ================================================================


// ────────────────────────────────────────────────────────────────
//  Внутренняя реализация эффектов (KillFX)
// ────────────────────────────────────────────────────────────────
namespace KillFX {

    constexpr float kComboWindow = 2.5f;
    constexpr float kGravityLight = 220.f;
    constexpr float kGravityMed = 320.f;
    constexpr float kGravityHeavy = 420.f;
    constexpr float kSlowmoDuration = 0.6f;
    constexpr float kSlowmoScale = 0.15f;

    inline float RandRange(float lo, float hi) {
        return lo + (static_cast<float>(rand() % 10000) / 10000.f) * (hi - lo);
    }
    inline float Clamp01(float v) {
        return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
    }

    // ── Audio ────────────────────────────────────────────────────────
    void PlayKillSound() {
        static bool        s_warned = false;
        static std::string s_cachedPath;

        switch (Menu::Misc::KillSoundSel) {
        case 0: s_cachedPath = Assets::Sounds::Kill1(); break;
        case 1: s_cachedPath = Assets::Sounds::Kill2(); break;
        case 2: s_cachedPath = Assets::Sounds::Kill3(); break;
        case 3: s_cachedPath = Assets::Sounds::Custom(Menu::Misc::KillSoundCustom); break;
        default: return;
        }
        if (s_cachedPath.empty()) return;

        const char* path = s_cachedPath.c_str();
        if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
            if (!s_warned) {
                s_warned = true;
                char msg[MAX_PATH + 64];
                std::snprintf(msg, sizeof(msg),
                    "[KILL] sound not found: %s (fallback to system)", path);
                Log(msg);
            }
            PlaySoundA(reinterpret_cast<LPCSTR>(SND_ALIAS_SYSTEMASTERISK),
                nullptr, SND_ALIAS_ID | SND_ASYNC);
            return;
        }
        PlaySoundA(path, nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
    }

    // ── State ────────────────────────────────────────────────────────
    struct ComboState {
        float lastKillTime = 0.f;
        int   count = 0;
        int Register(float now) {
            if (now - lastKillTime < kComboWindow) ++count;
            else                                   count = 1;
            lastKillTime = now;
            return count;
        }
    };
    static ComboState s_combo;

    struct ScreenShake {
        float amplitude = 0.f, duration = 0.f, remaining = 0.f;
        void Trigger(float amp, float dur) { amplitude = amp; duration = dur; remaining = dur; }
        ImVec2 Offset(float dt) {
            if (remaining <= 0.f) return ImVec2(0.f, 0.f);
            remaining = std::max(0.f, remaining - dt);
            const float k = remaining / duration;
            const float amp = amplitude * k;
            return ImVec2(RandRange(-amp, amp), RandRange(-amp, amp));
        }
    };
    static ScreenShake s_shake;

    struct SlowMoState {
        float remaining = 0.f;
        void Trigger() { remaining = kSlowmoDuration; }
        float GetScale() {
            if (remaining <= 0.f) return 1.f;
            const float p = remaining / kSlowmoDuration;
            if (p < 0.2f) return 1.f - (p / 0.2f) * (1.f - kSlowmoScale);
            return kSlowmoScale;
        }
        void Update(float realDt) {
            if (remaining > 0.f) remaining = std::max(0.f, remaining - realDt);
        }
    };
    static SlowMoState s_slowmo;

    // ── Particles ────────────────────────────────────────────────────
    enum ParticleType : int {
        PT_Hit = 0,
        PT_Kill = 1,
        PT_Totem = 2,
        PT_Crit = 3,
        PT_Ring = 4,
        PT_Beam = 5,
    };

    struct Particle {
        ImVec2 pos{};
        ImVec2 vel{};
        ImU32  color = 0;
        float  life = 0.f;
        float  maxLife = 1.f;
        float  size = 1.f;
        int    type = 0;
        bool   glow = false;
    };

    struct ComboText {
        ImVec2 pos{};
        float  life = 0.f;
        float  maxLife = 1.f;
        float  angle = 0.f;
        float  scale = 1.f;
        int    combo = 1;
    };

    static std::vector<Particle>  s_particles;
    static std::vector<ComboText> s_comboTexts;
    static float                  s_xpBarValue = 0.f;

    // ── Generators ───────────────────────────────────────────────────
    namespace {
        void EmitBurst(ImVec2 origin, int count, float speedMin, float speedMax,
            ImU32 color, float lifeMin, float lifeMax,
            float sizeMin, float sizeMax, int type, bool glow)
        {
            for (int i = 0; i < count; ++i) {
                const float angle = RandRange(0.f, 6.2831853f);
                const float speed = RandRange(speedMin, speedMax);
                Particle p;
                p.pos = origin;
                p.vel = ImVec2(std::cos(angle) * speed, std::sin(angle) * speed);
                p.color = color;
                p.maxLife = RandRange(lifeMin, lifeMax);
                p.life = p.maxLife;
                p.size = RandRange(sizeMin, sizeMax);
                p.type = type;
                p.glow = glow;
                s_particles.push_back(p);
            }
        }
    } // anonymous

    void SpawnHit(ImVec2 pos) {
        for (int i = 0; i < 24; ++i) {
            Particle p;
            p.pos = pos;
            p.vel = ImVec2(RandRange(-120.f, 120.f), RandRange(-180.f, -60.f));
            p.color = IM_COL32(255, static_cast<int>(RandRange(200, 255)), 50, 255);
            p.maxLife = RandRange(0.4f, 0.9f);
            p.life = p.maxLife;
            p.size = RandRange(2.f, 5.f);
            p.type = PT_Hit;
            p.glow = true;
            s_particles.push_back(p);
        }
    }

    void SpawnKill(ImVec2 pos) {
        for (int i = 0; i < 50; ++i) {
            Particle p;
            p.pos = ImVec2(pos.x + RandRange(-10.f, 10.f),
                pos.y + RandRange(-200.f, 200.f));
            p.vel = ImVec2(RandRange(-5.f, 5.f), RandRange(-100.f, -300.f));
            p.color = IM_COL32(255, 100, 50, 255);
            p.maxLife = RandRange(0.4f, 0.8f);
            p.life = p.maxLife;
            p.size = RandRange(5.f, 15.f);
            p.type = PT_Beam;
            p.glow = true;
            s_particles.push_back(p);
        }
        EmitBurst(pos, 80, 100.f, 500.f, IM_COL32(255, 120, 40, 255),
            0.5f, 1.1f, 3.f, 7.f, PT_Kill, true);
        EmitBurst(pos, 48, 300.f, 450.f, IM_COL32(255, 180, 60, 255),
            0.6f, 0.6f, 4.f, 8.f, PT_Ring, true);
    }

    void SpawnTotem(ImVec2 pos) {
        for (int i = 0; i < 140; ++i) {
            const float angle = RandRange(0.f, 6.2831853f);
            const float speed = RandRange(120.f, 480.f);
            Particle p;
            p.pos = pos;
            p.vel = ImVec2(std::cos(angle) * speed, std::sin(angle) * speed);
            p.color = (RandRange(0.f, 1.f) > 0.5f)
                ? IM_COL32(255, 215, 0, 255)
                : IM_COL32(120, 255, 120, 255);
            p.maxLife = RandRange(0.7f, 1.6f);
            p.life = p.maxLife;
            p.size = RandRange(3.f, 8.f);
            p.type = PT_Totem;
            p.glow = true;
            s_particles.push_back(p);
        }
        s_xpBarValue = 1.f;
    }

    void SpawnCrit(ImVec2 pos) {
        EmitBurst(pos, 16, 60.f, 180.f, IM_COL32(255, 255, 210, 255),
            0.35f, 0.7f, 2.f, 4.f, PT_Crit, true);
    }

    void SpawnMogged(ImVec2 pos, int combo) {
        ComboText t;
        t.pos = ImVec2(pos.x + RandRange(-30.f, 30.f),
            pos.y + RandRange(-80.f, -20.f));
        t.maxLife = 1.8f + (combo > 1 ? 0.3f * (combo - 1) : 0.f);
        t.life = t.maxLife;
        t.angle = -0.35f + RandRange(-0.05f, 0.05f);
        t.scale = 1.f + 0.2f * (combo > 1 ? (combo - 1) : 0);
        t.combo = combo;
        s_comboTexts.push_back(t);
    }

    // ── Rendering ────────────────────────────────────────────────────
    void DrawLetterbox(ImDrawList* dl, float intensity) {
        if (intensity <= 0.f) return;
        const float h = ImGui::GetIO().DisplaySize.y;
        const float barHeight = h * 0.12f * intensity;
        const ImU32 black = IM_COL32(0, 0, 0, static_cast<int>(255 * intensity));
        dl->AddRectFilled(ImVec2(0, 0),
            ImVec2(ImGui::GetIO().DisplaySize.x, barHeight), black);
        dl->AddRectFilled(ImVec2(0, h - barHeight),
            ImVec2(ImGui::GetIO().DisplaySize.x, h), black);
    }

    void DrawXPBar(float progress) {
        if (progress <= 0.f) return;
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        if (!dl) return;
        const ImGuiIO& io = ImGui::GetIO();
        const float w = io.DisplaySize.x * 0.6f;
        const float x = (io.DisplaySize.x - w) * 0.5f;
        const float y = io.DisplaySize.y - 70.f;
        const float h = 8.f;

        dl->AddRectFilled(ImVec2(x - 4.f, y - 4.f),
            ImVec2(x + w + 4.f, y + h + 4.f),
            IM_COL32(0, 0, 0, 200), 6.f);
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h),
            IM_COL32(20, 20, 20, 220), 4.f);

        const float fillW = w * progress;
        dl->AddRectFilledMultiColor(
            ImVec2(x, y), ImVec2(x + fillW, y + h),
            IM_COL32(150, 255, 150, 255), IM_COL32(150, 255, 150, 255),
            IM_COL32(60, 200, 60, 255), IM_COL32(60, 200, 60, 255));
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + fillW, y + h * 0.4f),
            IM_COL32(255, 255, 255, 80));

        const float sweep =
            std::fmod(static_cast<float>(ImGui::GetTime()) * 600.f, w);
        if (sweep < fillW) {
            dl->AddRectFilledMultiColor(
                ImVec2(x + sweep, y), ImVec2(x + sweep + 30.f, y + h),
                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 120),
                IM_COL32(255, 255, 255, 120), IM_COL32(255, 255, 255, 0));
        }
    }

    void DrawComboTexts(ImDrawList* dl) {
        if (s_comboTexts.empty()) return;
        ImFont* font = ImGui::GetFont();
        const float baseSize = ImGui::GetFontSize();

        for (size_t i = 0; i < s_comboTexts.size(); ++i) {
            ComboText& t = s_comboTexts[i];
            if (t.life <= 0.f) continue;

            const float ratio = t.life / t.maxLife;
            float alpha = 1.f;
            if (ratio > 0.85f)      alpha = (1.f - ratio) / 0.15f;
            else if (ratio < 0.3f)  alpha = ratio / 0.3f;
            alpha = Clamp01(alpha);

            float pop = 1.f;
            if (ratio > 0.85f) {
                const float a = (1.f - ratio) / 0.15f;
                pop = 0.5f + 0.5f * (1.f - (1.f - a) * (1.f - a));
            }
            const float scale = t.scale * pop;

            char label[64];
            if (t.combo > 1) std::snprintf(label, sizeof(label), "MOGGED x%d", t.combo);
            else             std::snprintf(label, sizeof(label), "MOGGED");

            const float drawSize = baseSize * 2.5f * scale;
            const ImVec2 ts =
                font->CalcTextSizeA(drawSize, FLT_MAX, 0.f, label);
            const ImVec2 half(ts.x * 0.5f, ts.y * 0.5f);
            const ImVec2 c = t.pos;

            const float co = std::cos(t.angle);
            const float si = std::sin(t.angle);
            // лямбда-ротация
            auto rotate = [&](ImVec2 v) -> ImVec2 {
                return ImVec2(c.x + v.x * co - v.y * si,
                    c.y + v.x * si + v.y * co);
                };

            const float padX = 16.f * scale;
            const float padY = 8.f * scale;
            const ImVec2 p0 = rotate(ImVec2(-half.x - padX, -half.y - padY));
            const ImVec2 p1 = rotate(ImVec2(half.x + padX, -half.y - padY));
            const ImVec2 p2 = rotate(ImVec2(half.x + padX, half.y + padY));
            const ImVec2 p3 = rotate(ImVec2(-half.x - padX, half.y + padY));

            dl->AddQuadFilled(p0, p1, p2, p3,
                IM_COL32(10, 10, 10, static_cast<int>(240 * alpha)));
            dl->AddQuad(p0, p1, p2, p3,
                IM_COL32(255, 40, 40, static_cast<int>(255 * alpha)),
                2.f * scale);

            const ImVec2 origin = rotate(ImVec2(-half.x, -half.y));
            const ImU32 glowCol =
                IM_COL32(255, 40, 40, static_cast<int>(120 * alpha));
            const ImU32 textCol =
                IM_COL32(255, 255, 255, static_cast<int>(255 * alpha));

            for (float dx = -2.f; dx <= 2.f; dx += 2.f) {
                for (float dy = -2.f; dy <= 2.f; dy += 2.f) {
                    if (dx == 0.f && dy == 0.f) continue;
                    dl->AddText(font, drawSize,
                        ImVec2(origin.x + dx * scale, origin.y + dy * scale),
                        glowCol, label);
                }
            }
            dl->AddText(font, drawSize, origin, textCol, label);
        }
    }

    // ── Main loop ────────────────────────────────────────────────────
    void UpdateAndRender(float realDt) {
        s_slowmo.Update(realDt);
        const float dt = realDt * s_slowmo.GetScale();

        if (s_particles.empty() && s_xpBarValue <= 0.f &&
            s_comboTexts.empty() && s_slowmo.remaining <= 0.f) return;

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        if (!dl) return;

        const ImVec2 shake = s_shake.Offset(realDt);

        // Letterbox + общий затемняющий слой
        const float slowmoIntensity =
            s_slowmo.GetScale() < 0.9f ? (1.f - s_slowmo.GetScale()) : 0.f;
        if (slowmoIntensity > 0.f) {
            DrawLetterbox(dl, slowmoIntensity);
            const ImU32 vigCol =
                IM_COL32(0, 0, 0, static_cast<int>(100 * slowmoIntensity));
            dl->AddRectFilled(ImVec2(0, 0), ImGui::GetIO().DisplaySize, vigCol);
        }

        if (s_xpBarValue > 0.f) {
            DrawXPBar(s_xpBarValue);
            s_xpBarValue = std::max(0.f, s_xpBarValue - dt * 0.3f);
        }

        // Физика частиц
        for (size_t i = 0; i < s_particles.size(); ++i) {
            Particle& p = s_particles[i];
            p.pos.x += p.vel.x * dt;
            p.pos.y += p.vel.y * dt;
            switch (p.type) {
            case PT_Hit:   p.vel.y += kGravityMed;              break;
            case PT_Beam:  p.vel.y += kGravityLight * 0.2f;     break;
            case PT_Kill:
            case PT_Totem: p.vel.y += kGravityLight;            break;
            case PT_Ring:  p.vel.x *= (1.f - 0.1f * dt * 60.f);
                p.vel.y *= (1.f - 0.1f * dt * 60.f); break;
            default:       p.vel.y += kGravityHeavy;            break;
            }
            p.life -= dt;
        }

        // Рендер частиц
        for (size_t i = 0; i < s_particles.size(); ++i) {
            const Particle& p = s_particles[i];
            if (p.life <= 0.f) continue;

            const float ratio = p.life / p.maxLife;
            const int   baseA = static_cast<int>((p.color >> 24) & 0xFF);
            const ImU32 col = (p.color & 0x00FFFFFF)
                | (static_cast<int>(baseA * ratio) << 24);
            const ImVec2 pp(p.pos.x + shake.x, p.pos.y + shake.y);

            if (p.glow) {
                const ImU32 gcol = (col & 0x00FFFFFF)
                    | (static_cast<int>(baseA * ratio * 0.3f) << 24);
                switch (p.type) {
                case PT_Hit:
                    dl->AddCircleFilled(pp, p.size * ratio * 2.5f, gcol, 16);
                    break;
                case PT_Beam:
                    dl->AddRectFilled(ImVec2(pp.x - p.size, pp.y - 50.f),
                        ImVec2(pp.x + p.size, pp.y + 50.f),
                        gcol);
                    break;
                case PT_Kill:
                    dl->AddCircleFilled(pp, p.size * ratio * 2.0f, gcol, 12);
                    break;
                case PT_Totem:
                    dl->AddRectFilled(ImVec2(pp.x - p.size * 2, pp.y - p.size * 2),
                        ImVec2(pp.x + p.size * 2, pp.y + p.size * 2),
                        gcol, 3.f);
                    break;
                default: break;
                }
            }

            switch (p.type) {
            case PT_Hit:
                dl->AddCircleFilled(pp, p.size * ratio, col, 12);
                break;
            case PT_Beam:
                dl->AddRectFilled(ImVec2(pp.x - p.size * 0.5f, pp.y - 50.f),
                    ImVec2(pp.x + p.size * 0.5f, pp.y + 50.f), col);
                break;
            case PT_Kill:
                dl->AddCircleFilled(pp, p.size * ratio, col, 12);
                break;
            case PT_Totem:
                dl->AddRectFilled(ImVec2(pp.x - p.size, pp.y - p.size),
                    ImVec2(pp.x + p.size, pp.y + p.size), col, 2.f);
                dl->AddRectFilled(
                    ImVec2(pp.x - p.size, pp.y - p.size),
                    ImVec2(pp.x - p.size * 0.2f, pp.y - p.size * 0.2f),
                    (col & 0x00FFFFFF)
                    | (static_cast<int>(baseA * ratio * 0.6f) << 24));
                break;
            case PT_Crit:
                dl->AddLine(ImVec2(pp.x - p.size, pp.y - p.size),
                    ImVec2(pp.x + p.size, pp.y + p.size), col, 2.f);
                dl->AddLine(ImVec2(pp.x - p.size, pp.y + p.size),
                    ImVec2(pp.x + p.size, pp.y - p.size), col, 2.f);
                break;
            case PT_Ring: {
                const float r = (1.f - ratio) * 120.f + 10.f;
                dl->AddCircle(pp, r, col, 32, 4.f * ratio);
                break;
            }
            }
        }

        // Чистка мёртвых частиц
        s_particles.erase(
            std::remove_if(s_particles.begin(), s_particles.end(),
                [](const Particle& p) { return p.life <= 0.f; }),
            s_particles.end());

        // MOGGED-текст (Foreground)
        if (!s_comboTexts.empty()) {
            ImDrawList* fg = ImGui::GetForegroundDrawList();
            if (fg) {
                DrawComboTexts(fg);
                for (size_t i = 0; i < s_comboTexts.size(); ++i)
                    s_comboTexts[i].life -= dt;
                s_comboTexts.erase(
                    std::remove_if(s_comboTexts.begin(), s_comboTexts.end(),
                        [](const ComboText& t) { return t.life <= 0.f; }),
                    s_comboTexts.end());
            }
        }
    }

    void OnKill(ImVec2 center) {
        const int combo = s_combo.Register(static_cast<float>(ImGui::GetTime()));
        SpawnKill(center);
        SpawnTotem(center);
        SpawnCrit(center);
        SpawnMogged(center, combo);
        s_slowmo.Trigger();
        s_shake.Trigger(15.f, 0.4f);
        PlayKillSound();
    }

} // namespace KillFX

// ────────────────────────────────────────────────────────────────
//  Публичный API в namespace Misc (там, где ожидает проект)
// ────────────────────────────────────────────────────────────────
void Misc::ProcessKillEffect() {
    if (!Menu::Misc::KillEffect)     return;
    if (!IsHeapPtr(localController)) return;

    const uintptr_t tracking =
        SRPtr(localController + PlayerController::m_pActionTrackingServices, 0);
    if (!IsHeapPtr(tracking)) return;

    const int kills = SRI32(tracking + ActionTracking::m_iNumRoundKills, 0);
    if (lastKillCount < 0) { lastKillCount = kills; return; }

    if (kills > lastKillCount) {
        lastKillCount = kills;
        const ImVec2 center(ImGui::GetIO().DisplaySize.x * 0.5f,
            ImGui::GetIO().DisplaySize.y * 0.5f);
        KillFX::OnKill(center);
    }
    else if (kills < lastKillCount) {
        lastKillCount = kills;
    }
}

void Misc::SpawnKillEffect(ImVec2 pos) { KillFX::SpawnKill(pos); }
void Misc::SpawnHitEffect(ImVec2 pos) { KillFX::SpawnHit(pos); }
void Misc::SpawnTotemEffect(ImVec2 pos) { KillFX::SpawnTotem(pos); }
void Misc::SpawnCritEffect(ImVec2 pos) { KillFX::SpawnCrit(pos); }
void Misc::SpawnMoggedEffect(ImVec2 pos, int combo) {
    KillFX::SpawnMogged(pos, combo);
}
void Misc::UpdateKillEffects(float dt) { KillFX::UpdateAndRender(dt); }

// ================================================================
//  CHAT SPAMMER
// ================================================================

// ================================================================
//  УТИЛИТЫ
// ================================================================
static void SanitizeChat(const std::string& in, char* out, size_t outSize) {
    if (!out || outSize == 0) return;
    size_t j = 0;
    for (size_t i = 0; i < in.size() && j < outSize - 2; ++i) {
        char c = in[i];
        if (c == '"')             out[j++] = '\'';
        else if (c == '\n' || c == '\r') out[j++] = ' ';
        else                      out[j++] = c;
    }
    out[j] = 0;
}

static std::string TrimString(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    if (a == std::string::npos || b == std::string::npos) return "";
    return s.substr(a, b - a + 1);
}

// ================================================================
//  AUTO-EZ STATE
// ================================================================
namespace AutoEz {
    static std::vector<std::string> s_templates;
    static std::mt19937             s_rng{ std::random_device{}() };
    static size_t                   s_idx = 0;
}

// ================================================================
//  JSON PARSER (минимальный — массив строк)
// ================================================================
static bool ParseEzJson(const std::string& json, std::vector<std::string>& out) {
    out.clear();
    size_t pos = json.find("\"templates\"");
    if (pos == std::string::npos) pos = 0;
    pos = json.find('[', pos);
    if (pos == std::string::npos) return false;
    size_t end = json.find(']', pos);
    if (end == std::string::npos) return false;

    size_t i = pos + 1;
    while (i < end) {
        while (i < end && (json[i] == ' ' || json[i] == '\n' ||
            json[i] == '\r' || json[i] == ',' || json[i] == '\t')) i++;
        if (i >= end || json[i] != '"') break;
        i++;
        std::string text;
        bool escape = false;
        while (i < end) {
            char c = json[i];
            if (escape) {
                switch (c) {
                case 'n': text += '\n'; break;
                case 't': text += '\t'; break;
                case 'r': text += '\r'; break;
                case '"': text += '"'; break;
                case '\\': text += '\\'; break;
                default: text += c; break;
                }
                escape = false;
            }
            else if (c == '\\') escape = true;
            else if (c == '"')  break;
            else                text += c;
            i++;
        }
        text = TrimString(text);
        if (!text.empty()) out.push_back(text);
        i++;
    }
    return !out.empty();
}

// ================================================================
//  MISC::SendChatMessage
// ================================================================
// ================================================================
//  KEYBOARD INPUT — SendInput (Win32)
// ================================================================
static void SendKeyDown(WORD vk) {
    INPUT input = {};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = vk;
    input.ki.dwFlags = 0;
    SendInput(1, &input, sizeof(INPUT));
}

static void SendKeyUp(WORD vk) {
    INPUT input = {};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = vk;
    input.ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(1, &input, sizeof(INPUT));
}

static void SendKeyPress(WORD vk) {
    SendKeyDown(vk);
    Sleep(10);
    SendKeyUp(vk);
    Sleep(10);
}

// ★ Unicode-символ (для кириллицы)
static void SendUnicodeChar(wchar_t ch) {
    INPUT input[2] = {};
    input[0].type = INPUT_KEYBOARD;
    input[0].ki.wScan = ch;
    input[0].ki.dwFlags = KEYEVENTF_UNICODE;

    input[1].type = INPUT_KEYBOARD;
    input[1].ki.wScan = ch;
    input[1].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;

    SendInput(2, input, sizeof(INPUT));
}

// ★ UTF-8 → UTF-16
static std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return L"";
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (wlen <= 0) return L"";
    std::wstring wide(wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &wide[0], wlen);
    wide.pop_back(); // убираем \0
    return wide;
}

// ================================================================
//  SEND CHAT MESSAGE — эмуляция клавиш (SendInput)
// ================================================================
void Misc::SendChatMessage(const std::string& text, int target) {
    if (text.empty()) return;

    // ★ Работает только если окно CS2 активно
    HWND hGame = GetForegroundWindow();
    if (!hGame) return;

    // 1. Открыть чат (Enter)
    SendKeyPress(VK_RETURN);
    Sleep(80);   // ждём, пока чат откроется

    // 2. Напечатать команду say / say_team (латиница — через VkKeyScanA)
    const char* prefix = (target == 1) ? "say_team " : "say ";
    for (const char* p = prefix; *p; ++p) {
        SHORT vk = VkKeyScanA(*p);
        BYTE vkCode = LOBYTE(vk);
        BYTE shift = HIBYTE(vk) & 1;

        if (shift) SendKeyDown(VK_SHIFT);
        SendKeyDown(vkCode);
        Sleep(3);
        SendKeyUp(vkCode);
        if (shift) SendKeyUp(VK_SHIFT);
        Sleep(3);
    }

    // 3. Напечатать сообщение (Unicode — для кириллицы)
    std::wstring wide = Utf8ToWide(text);
    for (wchar_t c : wide) {
        SendUnicodeChar(c);
        Sleep(3);
    }

    // 4. Отправить (Enter)
    Sleep(50);
    SendKeyPress(VK_RETURN);
}


// ================================================================
//  MISC::ApplyChatSpammer
// ================================================================
void Misc::ApplyChatSpammer() {
    if (!g_chat.enabled) return;

    DWORD now = GetTickCount();
    DWORD delay = (DWORD)g_chat.delayMs;
    if (delay < 1500) delay = 1500;
    if (now - s_lastChatSend < delay) return;
    s_lastChatSend = now;

    std::vector<std::string> msgs;
    {
        std::string cur;
        for (char c : g_chat.messages) {
            if (c == '\n' || c == ';') {
                std::string t = TrimString(cur);
                if (!t.empty()) msgs.push_back(t);
                cur.clear();
            }
            else cur.push_back(c);
        }
        std::string t = TrimString(cur);
        if (!t.empty()) msgs.push_back(t);
    }
    if (msgs.empty()) return;

    std::string msg;
    if (g_chat.random) {
        std::uniform_int_distribution<size_t> d(0, msgs.size() - 1);
        msg = msgs[d(s_chatRng)];
    }
    else {
        if (s_chatMsgIndex >= msgs.size()) s_chatMsgIndex = 0;
        msg = msgs[s_chatMsgIndex++];
    }
    if (msg.empty()) return;
    SendChatMessage(msg, g_chat.target);
}

// ================================================================
//  MISC::ChatSpammerRun
// ================================================================
void Misc::ChatSpammerRun() {
    g_chat.enabled = Menu::Misc::ChatSpammer;
    g_chat.target = Menu::Misc::ChatTarget;
    g_chat.delayMs = Menu::Misc::ChatDelay;
    g_chat.random = Menu::Misc::ChatRandom;
    g_chat.messages = Menu::Misc::ChatMessages;
    ApplyChatSpammer();
}

// ================================================================
//  MISC::ChatSpammerInit
// ================================================================
void Misc::ChatSpammerInit() {
    g_chat.enabled = false;
    g_chat.target = 0;
    g_chat.delayMs = 1500;
    g_chat.random = false;
    g_chat.messages.clear();
    s_lastChatSend = 0;
    s_chatMsgIndex = 0;
    Log("[Chat] ChatSpammer disabled");
}

// ================================================================
//  AUTO-EZ — загрузка и триггер
// ================================================================
void Misc::LoadAutoEzTemplates() {
    AutoEz::s_templates.clear();
    const char* path = Menu::Misc::AutoEzFilePath;
    if (!path || !*path) {
        Log("[AutoEz] path is empty");
        return;
    }

    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        char buf[512];
        snprintf(buf, sizeof(buf), "[AutoEz] cannot open: %s", path);
        Log(buf);
        AutoEz::s_templates.push_back("{ENEMY} слился как даун");
        return;
    }
    std::stringstream ss;
    ss << file.rdbuf();
    std::string content = ss.str();
    file.close();

    if (ParseEzJson(content, AutoEz::s_templates)) {
        char buf[256];
        snprintf(buf, sizeof(buf), "[AutoEz] loaded %zu templates", AutoEz::s_templates.size());
        Log(buf);
    }
    else {
        Log("[AutoEz] parse failed — using default");
        AutoEz::s_templates.push_back("{ENEMY} слился как даун");
    }
}

static std::string ApplyPlaceholders(
    const std::string& tmpl,
    const std::string& enemyNick,
    int enemyHpBefore,
    const std::string& enemyWeapon,
    int myHp,
    bool isHeadshot,
    const std::string& myWeapon)
{
    std::string r = tmpl;
    auto repl = [&](const std::string& from, const std::string& to) {
        size_t p = 0;
        while ((p = r.find(from, p)) != std::string::npos) {
            r.replace(p, from.length(), to);
            p += to.length();
        }
        };
    repl("{ENEMY}", enemyNick.empty() ? "enemy" : enemyNick);
    repl("{ENEMY_HP}", std::to_string(enemyHpBefore));
    repl("{ENEMY_WEAPON}", enemyWeapon.empty() ? "weapon" : enemyWeapon);
    repl("{MY_HP}", std::to_string(myHp));
    repl("{MY_NAME}", "kroshik");
    repl("{WEAPON}", myWeapon.empty() ? "weapon" : myWeapon);
    repl("{HS}", isHeadshot ? "HEADSHOT" : "");
    return r;
}

// Очередь Auto-Ez сообщений — обрабатывается в главном потоке
static std::mutex              s_autoEzMtx;
static std::vector<std::pair<std::string, DWORD>> s_autoEzQueue;

void Misc::TriggerAutoEz(
    const std::string& enemyNick,
    int enemyHpBefore,
    const std::string& enemyWeapon,
    int myHp,
    bool isHeadshot,
    const std::string& myWeapon)
{
    if (!Menu::Misc::AutoEz) return;
    if (Menu::Misc::AutoEzOnlyHeadshot && !isHeadshot) return;

    if (AutoEz::s_templates.empty()) LoadAutoEzTemplates();
    if (AutoEz::s_templates.empty()) return;

    std::string tmpl;
    if (Menu::Misc::AutoEzRandom) {
        std::uniform_int_distribution<size_t> d(0, AutoEz::s_templates.size() - 1);
        tmpl = AutoEz::s_templates[d(AutoEz::s_rng)];
    }
    else {
        if (AutoEz::s_idx >= AutoEz::s_templates.size()) AutoEz::s_idx = 0;
        tmpl = AutoEz::s_templates[AutoEz::s_idx++];
    }
    if (tmpl.empty()) return;

    std::string msg = ApplyPlaceholders(tmpl, enemyNick, enemyHpBefore,
        enemyWeapon, myHp, isHeadshot, myWeapon);

    DWORD delay = (DWORD)Menu::Misc::AutoEzDelay;
    if (delay < 200) delay = 200;
    if (delay > 3000) delay = 3000;

    // ★ НЕ спавним поток! Кладём в очередь, а RunPresent отправит в главном потоке
    {
        std::lock_guard<std::mutex> lock(s_autoEzMtx);
        s_autoEzQueue.push_back({ msg, GetTickCount() + delay });
    }
}

// ★ Вызывать в главном потоке (из Misc::RunPresent)
void Misc::ProcessAutoEzQueue() {
    std::lock_guard<std::mutex> lock(s_autoEzMtx);
    DWORD now = GetTickCount();
    for (auto it = s_autoEzQueue.begin(); it != s_autoEzQueue.end(); ) {
        if (now >= it->second) {
            SendChatMessage(it->first, 0);
            it = s_autoEzQueue.erase(it);
        }
        else {
            ++it;
        }
    }
}

// ================================================================
//  BOMB INFO
// ================================================================
Misc::BombInfo Misc::ReadBombInfo() {
    BombInfo bi;
    if (!client) return bi;

    // ─── curTime (кэш 100 мс) ───
    static float s_cachedCurTime = 0.f;
    static DWORD s_lastCurTimeUpdate = 0;
    DWORD now = GetTickCount();
    if (now - s_lastCurTimeUpdate > 100) {
        s_lastCurTimeUpdate = now;
        uintptr_t gv = SRPtr(client + off::dwGlobalVars, 0);
        if (IsHeapPtr(gv)) {
            float t = SRF32(gv + 0x2C, 0.f);
            if (t > 1.f && t < 1e7f) s_cachedCurTime = t;
        }
    }
    float curTime = s_cachedCurTime;

    // ─── C4 (ИСПРАВЛЕНО) ───
// Используем OffsetsEx::Global::dwPlantedC4 вместо cs2_dumper::offsets::client_dll::dwPlantedC4
    uintptr_t c4 = SRPtr(client + OffsetsEx::Global::dwPlantedC4, 0);
    if (!IsHeapPtr(c4)) return bi;

    using namespace OffsetsEx::PlantedC4;

    uint8_t ticking = SRU8(c4 + m_bBombTicking, 0);
    uint8_t defused = SRU8(c4 + m_bBombDefused, 0);
    uint8_t defusing = SRU8(c4 + m_bBeingDefused, 0);

    // ★ Если ни ticking, ни defused — бомбы нет
    if (!ticking && !defused) return bi;

    bi.valid = true;
    bi.ticking = ticking != 0;
    bi.defused = defused != 0;
    bi.beingDefused = defusing != 0;

    int site = SRI32(c4 + m_nBombSite, -1);
    if (site < 0 || site > 1) site = -1;
    bi.site = site;

    // ─── Длины ───
    bi.timerLen = SRF32(c4 + m_flTimerLength, 40.f);
    bi.defuseLen = SRF32(c4 + m_flDefuseLength, 10.f);
    if (bi.timerLen < 1.f || bi.timerLen > 120.f) bi.timerLen = 40.f;
    if (bi.defuseLen < 1.f || bi.defuseLen > 30.f) bi.defuseLen = 10.f;

    // ─── Таймер взрыва ───
    float c4Blow = SRF32(c4 + m_flC4Blow, 0.f);
    if (curTime > 0.f && c4Blow > curTime) {
        float diff = c4Blow - curTime;
        if (diff < bi.timerLen + 10.f) {
            bi.timeLeft = diff;
        }
        else {
            bi.timeLeft = bi.timerLen; // fallback
        }
    }
    else {
        bi.timeLeft = bi.timerLen; // fallback (если curTime = 0 или c4Blow мусор)
    }
    if (bi.timeLeft < 0.f) bi.timeLeft = 0.f;
    if (bi.timeLeft > bi.timerLen + 5.f) bi.timeLeft = bi.timerLen;

    // ─── Дефьюз ───
    float defuseCd = SRF32(c4 + m_flDefuseCountDown, 0.f);
    if (curTime > 0.f && defuseCd > curTime) {
        float diff = defuseCd - curTime;
        if (diff < bi.defuseLen + 5.f) {
            bi.defuseLeft = diff;
        }
        else {
            bi.defuseLeft = 0.f;
        }
    }
    else {
        bi.defuseLeft = 0.f;
    }
    if (bi.defuseLeft < 0.f) bi.defuseLeft = 0.f;
    if (bi.defuseLeft > bi.defuseLen + 2.f) bi.defuseLeft = 0.f;

    // ─── Дефьюзер ───
    bi.defuserName[0] = 0;
    uint32_t hDef = SR<uint32_t>(c4 + m_hBombDefuser, 0);
    if (hDef && hDef != 0xFFFFFFFF && IsHeapPtr(entityList)) {
        uintptr_t defuserPawn = ResolveHandle(entityList, hDef & 0x7FFF);
        if (IsHeapPtr(defuserPawn)) {
            uintptr_t ctrl = 0;
            int pc = ESP::GetPlayerCount();
            for (int i = 0; i < pc; i++) {
                uintptr_t p = ESP::GetPlayerPawn(i);
                if (p == defuserPawn) { ctrl = ESP::GetPlayerController(i); break; }
            }
            if (IsHeapPtr(ctrl)) {
                char nameBuf[64] = { 0 };
                if (SafeReadPlayerName(ctrl, nameBuf, sizeof(nameBuf)))
                    SafeCopyName(bi.defuserName, sizeof(bi.defuserName), nameBuf);
            }
        }
    }
    if (bi.defuserName[0] == 0 && bi.beingDefused) {
        snprintf(bi.defuserName, sizeof(bi.defuserName), "defuser");
    }

    return bi;
}

void Misc::RenderBombHud() {
    if (!Menu::Misc::BombHud) return;
    BombInfo bi = ReadBombInfo();
    if (!bi.valid) return;

    // ★ Используем DrawList поверх игры (как и раньше)
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImGuiIO& io = ImGui::GetIO();
    if (!dl) return;

    // ★ Берем красивый шрифт из меню, чтобы HUD выглядел дорого
    ImFont* f = ImGui::GetFont(); // Берет дефолтный шрифт (Kroshik/Inter)
    if (!f) return;

    float scale = Menu::Misc::BombHudScale;
    if (scale < 0.7f) scale = 0.7f;
    if (scale > 1.5f) scale = 1.5f;

    const float pad = 12.f;
    const float w = 260.f * scale;
    const float h = 92.f * scale;
    const float fs = Menu::Style::FONT_SIZE_BODY * scale;

    float posX = Menu::Misc::BombHudX;
    float posY = Menu::Misc::BombHudY;
    if (posX <= 0.f) posX = io.DisplaySize.x - w - pad;

    ImVec2 p(posX, posY);
    ImVec2 e(p.x + w, p.y + h);

    static bool   s_dragging = false;
    static ImVec2 s_dragOffset(0.f, 0.f);

    bool mouseInRect = io.MousePos.x >= p.x && io.MousePos.x <= e.x &&
        io.MousePos.y >= p.y && io.MousePos.y <= e.y;

    // ★ ФИКС: Блокируем клики, если открыто меню
    bool menuCaptured = io.WantCaptureMouse || Menu::IsOpen();

    if (mouseInRect && !menuCaptured && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        s_dragging = true;
        s_dragOffset = ImVec2(io.MousePos.x - p.x, io.MousePos.y - p.y);
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) s_dragging = false;

    if (s_dragging) {
        posX = io.MousePos.x - s_dragOffset.x;
        posY = io.MousePos.y - s_dragOffset.y;
        if (posX < 0.f) posX = 0.f;
        if (posY < 0.f) posY = 0.f;
        if (posX + w > io.DisplaySize.x) posX = io.DisplaySize.x - w;
        if (posY + h > io.DisplaySize.y) posY = io.DisplaySize.y - h;
        Menu::Misc::BombHudX = posX;
        Menu::Misc::BombHudY = posY;
        p = ImVec2(posX, posY);
        e = ImVec2(p.x + w, p.y + h);
    }

    // ★ Красивые цвета из темы меню
    ImU32 bg = ImGui::ColorConvertFloat4ToU32(ImVec4(
        Menu::Style::SURFACE_CARD[0],
        Menu::Style::SURFACE_CARD[1],
        Menu::Style::SURFACE_CARD[2], 0.92f));

    ImU32 border = ImGui::ColorConvertFloat4ToU32(ImVec4(
        Menu::Style::BORDER_DEFAULT[0],
        Menu::Style::BORDER_DEFAULT[1],
        Menu::Style::BORDER_DEFAULT[2], 0.10f));

    ImU32 accent = ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_CheckMark]);
    ImU32 danger = IM_COL32(255, 70, 70, 255);
    ImU32 ok = IM_COL32(120, 255, 140, 255);

    float rounding = 8.f * scale;

    // Тень
    for (int i = 4; i >= 1; --i) {
        float k = (float)i / 4.f;
        dl->AddRectFilled(ImVec2(p.x - i, p.y - i + 2), ImVec2(e.x + i, e.y + i + 2),
            IM_COL32(0, 0, 0, (int)((1.f - k) * 50)), rounding + i);
    }

    dl->AddRectFilled(p, e, bg, rounding);
    dl->AddRect(p, e, border, rounding, 0, 1.f);

    // Акцентная полоска слева
    dl->AddRectFilled(ImVec2(p.x, p.y), ImVec2(p.x + 3.f * scale, e.y), accent, rounding, ImDrawFlags_RoundCornersLeft);

    if (mouseInRect && !s_dragging && !menuCaptured)
        dl->AddRect(p, e, IM_COL32(255, 255, 255, 80), rounding, 0, 1.5f);

    char head[64];
    if (bi.defused)      snprintf(head, sizeof(head), "BOMB DEFUSED");
    else if (bi.ticking) {
        if (bi.site == 0)      snprintf(head, sizeof(head), "C4  -  SITE A");
        else if (bi.site == 1) snprintf(head, sizeof(head), "C4  -  SITE B");
        else                   snprintf(head, sizeof(head), "C4  -  PLANTED");
    }
    else snprintf(head, sizeof(head), "C4");

    ImU32 headCol = bi.defused ? ok : danger;
    dl->AddText(f, fs, ImVec2(p.x + 12.f * scale, p.y + 8.f * scale), headCol, head);

    if (bi.ticking && !bi.defused) {
        char tb[32];
        snprintf(tb, sizeof(tb), "%.2f s", bi.timeLeft);
        ImU32 tcol = (bi.timeLeft < 5.f) ? danger : IM_COL32(255, 255, 255, 235);
        dl->AddText(f, fs * 1.4f, ImVec2(p.x + 12.f * scale, p.y + 26.f * scale), tcol, tb);

        float bw = w - 24.f * scale;
        float bh = 3.f * scale; // Чуть толще для современного вида
        float bx = p.x + 12.f * scale;
        float by = p.y + 26.f * scale + fs * 1.4f + 2.f * scale;
        float prog = 0.f;
        if (bi.timerLen > 0.1f) {
            prog = bi.timeLeft / bi.timerLen;
            if (prog < 0.f) prog = 0.f;
            if (prog > 1.f) prog = 1.f;
        }
        dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + bh), IM_COL32(40, 40, 48, 220), bh * 0.5f);
        ImU32 barCol = (prog < 0.15f) ? danger : (prog < 0.4f ? IM_COL32(255, 180, 60, 255) : ok);
        dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw * prog, by + bh), barCol, bh * 0.5f);
    }

    if (bi.beingDefused && !bi.defused) {
        bool willMake = (bi.defuseLeft > 0.f && bi.defuseLeft <= bi.timeLeft + 0.05f);
        char db[96];
        if (bi.defuserName[0])
            snprintf(db, sizeof(db), "%s  %.2f s", bi.defuserName, bi.defuseLeft);
        else
            snprintf(db, sizeof(db), "defusing  %.2f s", bi.defuseLeft);
        ImU32 dcol = willMake ? ok : danger;
        dl->AddText(f, fs * 0.9f, ImVec2(p.x + 12.f * scale, p.y + 60.f * scale), dcol, db);
    }
    else if (bi.defused) {
        dl->AddText(f, fs * 0.9f, ImVec2(p.x + 12.f * scale, p.y + 60.f * scale),
            IM_COL32(180, 180, 200, 255), "site clear");
    }
}

// ================================================================
//  CUSTOM SKY
// ================================================================
void Misc::ApplyCustomSky() {
    if (Menu::World::SkyPresetIndex <= 0) return;
    uintptr_t el = GetFreshEntityList();
    if (!IsHeapPtr(el)) return;
    using namespace OffsetsEx::EnvSky;
    int idx = Menu::World::SkyPresetIndex;
    if (idx < 0 || idx > 20) return;
    uintptr_t listAddr = el + EntityList::LIST_OFFSET;
    for (int ci = 0; ci < EntityList::MAX_CHUNKS; ci++) {
        uintptr_t chunk = SRPtr(listAddr + 8 * ci, 0);
        if (!IsHeapPtr(chunk)) continue;
        for (int j = 0; j < EntityList::IDENT_PER_CHUNK; j++) {
            uintptr_t identity = chunk + EntityList::IDENTITY_SIZE * j;
            uintptr_t ent = SRPtr(identity, 0);
            if (!IsHeapPtr(ent)) continue;
            uint8_t enabled = SRU8(ent + m_bEnabled, 0xFF);
            if (enabled > 1) continue;
            uintptr_t hMat = SRPtr(ent + m_hSkyMaterial, 0);
            if (!IsHeapPtr(hMat)) continue;
            uint8_t r = (uint8_t)(Menu::World::SkyboxTintColor[0] * 255.f);
            uint8_t g = (uint8_t)(Menu::World::SkyboxTintColor[1] * 255.f);
            uint8_t b = (uint8_t)(Menu::World::SkyboxTintColor[2] * 255.f);
            uint32_t tint = ((uint32_t)0xFF << 24) | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
            SW<uint32_t>(ent + m_vTintColor, tint);
            SF32(ent + m_flBrightnessScale, 1.0f);
            return;
        }
    }
}

// ================================================================
//  NICKNAME
// ================================================================
static std::string  s_originalName;
static size_t       s_animPos = 0;
static DWORD        s_animLastTick = 0;
static DWORD        s_nickLastChange = 0;
static std::string  s_lastPushedName;
static std::string  s_lastSetinfoName;
static DWORD        s_lastSetinfoTime = 0;

static const char* kRandomNicks[] = {
    "kroshik", "shadow", "ghost", "reaper", "viper", "fox",
    "wolf", "raven", "blaze", "storm", "night", "phantom",
    "steel", "frost", "ember", "venom", "echo", "zenith",
    "apex", "nova", "onyx", "quartz", "rune", "saber",
    "titan", "umbra", "vortex", "wraith", "xenon", "yeti"
};

static void PushNickname(const std::string& name, bool sendSetInfo) {
    if (name.empty()) return;

    std::string clipped = name;
    if (clipped.size() > 32) clipped.resize(32);

    if (IsHeapPtr(Misc::localController)) {
        SafeWritePlayerName(Misc::localController, clipped.c_str());
    }

    if (s_lastPushedName == clipped) return;
    s_lastPushedName = clipped;

    NetName::SetName(clipped);
    NetName::SetEnabled(true);

    if (!sendSetInfo) return;

    DWORD now = GetTickCount();
    if (s_lastSetinfoName == clipped && now - s_lastSetinfoTime < 2500) return;
    if (now - s_lastSetinfoTime < 2500) return;

    s_lastSetinfoTime = now;
    s_lastSetinfoName = clipped;
    NetNameApply(clipped.c_str());
}

void Misc::ApplyNicknameTypewriter() {
    if (!Menu::Misc::NicknameTypewriter) return;
    if (!IsHeapPtr(localController)) return;

    if (s_originalName.empty()) {
        char buf[64] = { 0 };
        if (SafeReadPlayerName(localController, buf, sizeof(buf))) {
            s_originalName = buf;
        }
    }
    if (s_originalName.empty()) return;

    DWORD now = GetTickCount();
    DWORD speedMs = (DWORD)Menu::Misc::NicknameTypeSpeedMs;
    if (speedMs < 500)  speedMs = 500;
    if (speedMs > 3000) speedMs = 3000;

    if (now - s_animLastTick < speedMs) return;
    s_animLastTick = now;

    std::string base = Menu::Misc::NicknamePrefix;
    std::string name = s_originalName;

    s_animPos++;
    if (s_animPos > base.size() + 20) {
        s_animPos = 0;
        std::string finalName = base + name;
        PushNickname(finalName, true);
        return;
    }

    std::string result;
    if (s_animPos <= base.size()) result = base.substr(0, s_animPos);
    else                          result = base;
    result += name;

    PushNickname(result, false);
}

void Misc::ApplyRandomNickname() {
    if (!Menu::Misc::RandomNickname) return;
    if (!IsHeapPtr(localController)) return;

    DWORD now = GetTickCount();
    DWORD interval = (DWORD)Menu::Misc::RandomNickIntervalMs;
    if (interval < 1000)  interval = 1000;
    if (interval > 10000) interval = 10000;

    if (now - s_nickLastChange < interval) return;
    s_nickLastChange = now;

    static std::mt19937 rng{ std::random_device{}() };
    int mode = Menu::Misc::RandomNickMode;
    std::string newName;

    if (mode == 0) {
        std::uniform_int_distribution<size_t> d(0,
            sizeof(kRandomNicks) / sizeof(kRandomNicks[0]) - 1);
        newName = kRandomNicks[d(rng)];
    }
    else if (mode == 1) {
        int pc = ESP::GetPlayerCount();
        if (pc > 1) {
            std::uniform_int_distribution<int> d(0, pc - 1);
            int tries = 0;
            int idx = d(rng);
            while (tries < pc) {
                uintptr_t ctrl = ESP::GetPlayerController(idx);
                if (ctrl && ctrl != localController) {
                    char buf[64] = { 0 };
                    if (SafeReadPlayerName(ctrl, buf, sizeof(buf)) && buf[0]) {
                        newName = buf;
                        break;
                    }
                }
                idx = (idx + 1) % pc;
                tries++;
            }
        }
        if (newName.empty()) {
            std::uniform_int_distribution<size_t> d(0,
                sizeof(kRandomNicks) / sizeof(kRandomNicks[0]) - 1);
            newName = kRandomNicks[d(rng)];
        }
    }
    else if (mode == 2) {
        std::uniform_int_distribution<int> d(0, 25);
        int len = 6 + (rng() % 6);
        for (int i = 0; i < len; i++) newName.push_back('a' + d(rng));
    }
    else return;

    PushNickname(newName, true);
}

// ================================================================
//  ★ AUTOPEEK PRE-TICK — FIXED
// ================================================================
static void AutoPeekPreTick() {
    if (!Misc::client) return;

    // ── Round check через CGameRules (НЕ GlobalVars!)
    uintptr_t proxy = SRPtr(Misc::client + off::dwGameRules, 0);
    if (IsHeapPtr(proxy)) {
        uintptr_t rules = SRPtr(proxy + 0x8, 0);
        if (!IsHeapPtr(rules))
            rules = SRPtr(proxy + 0x0, 0);
        if (IsHeapPtr(rules)) {
            int roundNum = SRI32(rules + OffsetsEx::GameRules::m_nRoundNumber, -1);
            if (roundNum >= 0 && roundNum <= 1000) {
                if (roundNum != s_lastRoundNumber_ap) {
                    if (s_lastRoundNumber_ap != -1) {
                        AutoPeek::Reset();
                        MLOG("[AutoPeek] Reset (round changed %d -> %d)",
                            s_lastRoundNumber_ap, roundNum);
                    }
                    s_lastRoundNumber_ap = roundNum;
                }
            }
        }
    }

    // ── Death check через lifeState
    if (IsHeapPtr(Misc::localPawn)) {
        uint8_t life = SRU8(Misc::localPawn + OffsetsEx::BaseEntity::m_lifeState, 0);
        bool alive = (life == 0);
        if (s_wasAlive_ap && !alive) {
            AutoPeek::Reset();
            Log("[AutoPeek] Reset (died)");
        }
        s_wasAlive_ap = alive;
    }
}

// ================================================================
//  RUN WORLD
// ================================================================
#pragma optimize("", off)
__declspec(noinline)
void Misc::RunWorldGuarded() {
    __try {
        s_worldStep = 1;  ApplyNoRecoil();
        s_worldStep = 2;  ApplyNoSmoke();
        s_worldStep = 3;  ApplyNoSmokeWorld();
        s_worldStep = 4;  ApplyNoDecals();
        s_worldStep = 5;  ApplyNoSky();
        s_worldStep = 6;  ApplyFog();
        s_worldStep = 7;  ApplySkyboxTint();
        s_worldStep = 8;  ApplyFullbright();
        s_worldStep = 9;  ApplyWeaponMods();
        s_worldStep = 10; ApplyThirdPerson();
        s_worldStep = 11; ApplyCustomSky();
        s_worldStep = 12; ApplyNicknameTypewriter();
        s_worldStep = 13; ApplyRandomNickname();
        s_worldStep = 14; ApplyAntiFlash();
        s_worldStep = 15; AutoPeek::Tick();
        s_worldStep = 0;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        s_worldStep = 0;
    }
}
#pragma optimize("", on)

void Misc::RunWorld() {
    UpdateLocalPawn();

    static DWORD s_lastNetNameTry = 0;
    if (!NetName::IsInitialized() &&
        (Menu::Misc::NicknameTypewriter || Menu::Misc::RandomNickname))
    {
        DWORD now = GetTickCount();
        if (now - s_lastNetNameTry > 3000) {
            s_lastNetNameTry = now;
            NetName::Init();
        }
    }

    AutoPeekPreTick();

    LONG prev = s_worldStep;
    RunWorldGuarded();

    if (prev != 0 && s_worldStep == 0) {
        char buf[64];
        snprintf(buf, sizeof(buf), "!!! Misc::RunWorld CRASHED at step %ld !!!", prev);
        Log(buf);
    }
}


void Misc::RunPresent() {
    ProcessKillEffect();
    LocalChat::Draw(); // ★ Отрисовка нашего лога
}
