// steam_login.h — Kroshik v2 AURORA
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "imgui/imgui.h"

namespace SteamLogin {

// ═════════════════════════════════════════════════════════════════
//  STRUCTS
// ═════════════════════════════════════════════════════════════════

struct PlayerSummary {
    bool        ok          = false;
    std::string error;
    std::string steamID64;
    std::string personaName;
    std::string realName;
    std::string profileUrl;
    std::string avatar;         // small (32x32)
    std::string avatarMedium;   // 64x64
    std::string avatarFull;     // 184x184
    std::string countryCode;
    long long   created     = 0;    // unix timestamp
    int         communityVisibility = 0;  // 1=private, 3=public
    int         personaState = 0;
};

struct Bans {
    bool ok                = false;
    std::string error;
    bool vacBanned         = false;
    int  numberOfVacBans   = 0;
    int  daysSinceLastBan  = 0;
    int  numberOfGameBans  = 0;
    bool communityBanned   = false;
    bool economyBan        = false;
    std::string economyBanType;
};

// ═════════════════════════════════════════════════════════════════
//  API KEY
// ═════════════════════════════════════════════════════════════════
void SetApiKey(const std::string& key);
std::string GetApiKey();

// ═════════════════════════════════════════════════════════════════
//  ID RESOLUTION
// ═════════════════════════════════════════════════════════════════

// Универсальный резолвер — принимает:
//  - https://steamcommunity.com/profiles/76561198...  → 64-bit
//  - https://steamcommunity.com/id/customname/         → через API
//  - 76561198...                                       → 64-bit
//  - STEAM_0:1:12345678                                → конвертирует
//  - [U:1:12345678]                                    → конвертирует
//  - steamID64                                         → возвращает как есть
std::string ResolveAny(const std::string& input);

// Конвертеры
std::string SteamIdToSteamID64(const std::string& steamId);
std::string SteamId3ToSteamID64(const std::string& steamId3);
bool        IsSteamID64(const std::string& s);
uint64_t    SteamID64FromU32(uint32_t u32);

// ═════════════════════════════════════════════════════════════════
//  PROFILE / BANS
// ═════════════════════════════════════════════════════════════════

PlayerSummary GetPlayerSummary(const std::string& steamId64);
Bans          GetPlayerBans(const std::string& steamId64);

// С кэшем — не перезапрашивает если запрос был < 5 мин назад
PlayerSummary LoadProfileCached(const std::string& steamId64,
                                 Bans& outBans);

// Синхронные обёртки для совместимости со старым кодом
inline PlayerSummary Steam_ResolveAndLoad(const std::string& raw) {
    std::string id64 = ResolveAny(raw);
    if (id64.empty()) { PlayerSummary s; s.ok = false; s.error = "bad id"; return s; }
    return GetPlayerSummary(id64);
}

inline std::string Steam_ResolveAny(const std::string& raw) {
    return ResolveAny(raw);
}

inline void Steam_LoadProfileCached(const std::string& id64,
                                     PlayerSummary& outSum,
                                     Bans& outBans)
{
    outSum = LoadProfileCached(id64, outBans);
}

// Кэш текущего пользователя (для Watermark / HUD)
PlayerSummary GetCachedSummary();
void          SetCachedSummary(const PlayerSummary& s);
void          ClearCache();

// ═════════════════════════════════════════════════════════════════
//  AVATAR → ImGui texture
// ═════════════════════════════════════════════════════════════════
// Загружает PNG/JPG с URL, декодирует через stb_image,
// возвращает ImTextureID через твой TextureLoader или D3D11.
// Если TextureLoader не умеет URL — использует свой путь через WinHTTP.
ImTextureID LoadAvatarTexture(const std::string& url);

// Освободить все загруженные аватарки
void FreeAvatarTextures();

// ═════════════════════════════════════════════════════════════════
//  HTTP (внутреннее, но можно использовать)
// ═════════════════════════════════════════════════════════════════
std::string HttpGet(const std::string& url,
                    const std::string& userAgent = "Kroshik/2.0");

// Скачивает бинарные данные (для PNG аватарки)
std::vector<uint8_t> HttpGetBinary(const std::string& url);

} // namespace SteamLogin