// steam_login.cpp — Kroshik v2 AURORA
#include "steam_login.h"
#include "Assets.h"

#include <Windows.h>
#include <winhttp.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <ctime>
#include <mutex>
#include <map>
#include <regex>
#include <sstream>

#pragma comment(lib, "winhttp.lib")

extern void Log(const char* text);

// ═════════════════════════════════════════════════════════════════
//  ВНЕШНИЙ TextureLoader — если есть в проекте
// ═════════════════════════════════════════════════════════════════
// Если у тебя TextureLoader умеет создавать текстуру из памяти —
// используй его. Иначе раскомментируй stub ниже и подключи свой D3D11.
//
// namespace TextureLoader {
//     ImTextureID LoadTextureFromMemory(const uint8_t* data, size_t size);
// }

namespace SteamLogin {

    // ═════════════════════════════════════════════════════════════════
    //  STATE
    // ═════════════════════════════════════════════════════════════════
    static std::string s_apiKey;
    static std::mutex  s_cacheMutex;

    static PlayerSummary s_cachedSummary;

    struct CacheEntry {
        PlayerSummary summary;
        Bans          bans;
        DWORD         timestamp;
    };
    static std::map<std::string, CacheEntry> s_profileCache;
    static constexpr DWORD CACHE_TTL = 5 * 60 * 1000; // 5 минут

    // загруженные аватарки (URL → texture)
    static std::map<std::string, ImTextureID> s_avatarCache;
    static std::mutex s_avatarMutex;

    // ═════════════════════════════════════════════════════════════════
    //  LOG
    // ═════════════════════════════════════════════════════════════════
    static void L(const std::string& msg) {
        Log(("[Steam] " + msg).c_str());
    }

    // ═════════════════════════════════════════════════════════════════
    //  API KEY
    // ═════════════════════════════════════════════════════════════════
    void SetApiKey(const std::string& key) { s_apiKey = key; }
    std::string GetApiKey() {
        if (!s_apiKey.empty()) return s_apiKey;

        // Fallback: читаем из assets/steam_api.txt
        std::string p = Assets::Path("steam_api.txt");
        FILE* f = nullptr;
        fopen_s(&f, p.c_str(), "r");
        if (f) {
            char buf[128] = { 0 };
            if (fgets(buf, sizeof(buf), f)) {
                std::string s = buf;
                // обрезаем \n \r
                while (!s.empty() && (s.back() == '\n' || s.back() == '\r'
                    || s.back() == ' '))
                    s.pop_back();
                s_apiKey = s;
            }
            fclose(f);
        }
        return s_apiKey;
    }

    // ═════════════════════════════════════════════════════════════════
    //  HTTP helpers
    // ═════════════════════════════════════════════════════════════════
    struct UrlParts {
        std::wstring host;
        std::wstring path;
        bool https = true;
        INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
    };

    static bool ParseUrl(const std::string& url, UrlParts& out) {
        std::string u = url;
        if (u.rfind("https://", 0) == 0) { out.https = true; u = u.substr(8); out.port = INTERNET_DEFAULT_HTTPS_PORT; }
        else if (u.rfind("http://", 0) == 0) { out.https = false; u = u.substr(7); out.port = INTERNET_DEFAULT_HTTP_PORT; }
        else return false;

        size_t slash = u.find('/');
        std::string host = (slash == std::string::npos) ? u : u.substr(0, slash);
        std::string path = (slash == std::string::npos) ? "/" : u.substr(slash);

        out.host = std::wstring(host.begin(), host.end());
        out.path = std::wstring(path.begin(), path.end());
        return true;
    }

    std::string HttpGet(const std::string& url, const std::string& userAgent) {
        UrlParts parts;
        if (!ParseUrl(url, parts)) return "";

        std::wstring ua(userAgent.begin(), userAgent.end());

        HINTERNET hSession = WinHttpOpen(ua.c_str(),
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!hSession) return "";

        WinHttpSetTimeouts(hSession, 5000, 5000, 8000, 8000);

        HINTERNET hConnect = WinHttpConnect(hSession, parts.host.c_str(),
            parts.port, 0);
        if (!hConnect) { WinHttpCloseHandle(hSession); return ""; }

        DWORD flags = WINHTTP_FLAG_REFRESH;
        if (parts.https) flags |= WINHTTP_FLAG_SECURE;

        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET",
            parts.path.c_str(), nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
        if (!hRequest) {
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return "";
        }

        BOOL ok = WinHttpSendRequest(hRequest,
            WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
        if (!ok) {
            WinHttpCloseHandle(hRequest);
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return "";
        }

        ok = WinHttpReceiveResponse(hRequest, nullptr);
        if (!ok) {
            WinHttpCloseHandle(hRequest);
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return "";
        }

        std::string result;
        DWORD avail = 0;
        do {
            avail = 0;
            if (!WinHttpQueryDataAvailable(hRequest, &avail)) break;
            if (avail == 0) break;

            std::vector<char> buf(avail);
            DWORD read = 0;
            if (!WinHttpReadData(hRequest, buf.data(), avail, &read)) break;
            if (read == 0) break;
            result.append(buf.data(), read);
        } while (avail > 0);

        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return result;
    }

    std::vector<uint8_t> HttpGetBinary(const std::string& url) {
        std::vector<uint8_t> result;
        UrlParts parts;
        if (!ParseUrl(url, parts)) return result;

        HINTERNET hSession = WinHttpOpen(L"Kroshik/2.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!hSession) return result;

        WinHttpSetTimeouts(hSession, 5000, 5000, 10000, 10000);

        HINTERNET hConnect = WinHttpConnect(hSession, parts.host.c_str(),
            parts.port, 0);
        if (!hConnect) { WinHttpCloseHandle(hSession); return result; }

        DWORD flags = WINHTTP_FLAG_REFRESH;
        if (parts.https) flags |= WINHTTP_FLAG_SECURE;

        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET",
            parts.path.c_str(), nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
        if (!hRequest) {
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return result;
        }

        if (!WinHttpSendRequest(hRequest,
            WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(hRequest, nullptr))
        {
            WinHttpCloseHandle(hRequest);
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return result;
        }

        DWORD avail = 0;
        do {
            avail = 0;
            if (!WinHttpQueryDataAvailable(hRequest, &avail)) break;
            if (avail == 0) break;

            size_t oldSize = result.size();
            result.resize(oldSize + avail);
            DWORD read = 0;
            if (!WinHttpReadData(hRequest, result.data() + oldSize, avail, &read))
                break;
            if (read < avail) result.resize(oldSize + read);
        } while (avail > 0);

        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return result;
    }

    // ═════════════════════════════════════════════════════════════════
    //  STEAM ID UTILS
    // ═════════════════════════════════════════════════════════════════
    bool IsSteamID64(const std::string& s) {
        if (s.size() != 17) return false;
        for (char c : s) if (c < '0' || c > '9') return false;
        if (s.rfind("7656119", 0) != 0) return false;
        return true;
    }

    uint64_t SteamID64FromU32(uint32_t u32) {
        return 76561197960265728ULL + (uint64_t)u32;
    }

    std::string SteamIdToSteamID64(const std::string& steamId) {
        // Формат: STEAM_0:1:12345678
        // Или STEAM_1:0:12345678
        if (steamId.rfind("STEAM_", 0) != 0) return "";

        std::regex re(R"(STEAM_(\d+):(\d+):(\d+))");
        std::smatch m;
        if (!std::regex_match(steamId, m, re)) return "";

        // m[1] = universe, m[2] = Y, m[3] = Z
        uint64_t y = std::stoull(m[2].str());
        uint64_t z = std::stoull(m[3].str());

        uint64_t id64 = 76561197960265728ULL + z * 2 + y;
        char buf[32];
        snprintf(buf, sizeof(buf), "%llu", (unsigned long long)id64);
        return buf;
    }

    std::string SteamId3ToSteamID64(const std::string& steamId3) {
        // Формат: [U:1:12345678]
        std::regex re(R"(\[U:1:(\d+)\])");
        std::smatch m;
        if (!std::regex_match(steamId3, m, re)) return "";

        uint64_t u32 = std::stoull(m[1].str());
        uint64_t id64 = SteamID64FromU32((uint32_t)u32);
        char buf[32];
        snprintf(buf, sizeof(buf), "%llu", (unsigned long long)id64);
        return buf;
    }

    // Скачивает XML через API и парсит steamID64 из vanityurl
    static std::string ResolveVanityURL(const std::string& vanity) {
        if (vanity.empty()) return "";

        std::string key = GetApiKey();
        if (key.empty()) {
            L("No API key — cannot resolve custom URL");
            return "";
        }

        char url[512];
        snprintf(url, sizeof(url),
            "https://api.steampowered.com/ISteamUser/ResolveVanityURL/v1/"
            "?key=%s&vanityurl=%s", key.c_str(), vanity.c_str());

        std::string resp = HttpGet(url);
        if (resp.empty()) return "";

        // Простейший парсинг: ищем "steamid":"..."
        auto pos = resp.find("\"steamid\"");
        if (pos == std::string::npos) return "";
        pos = resp.find(':', pos);
        if (pos == std::string::npos) return "";
        pos = resp.find('"', pos);
        if (pos == std::string::npos) return "";
        auto end = resp.find('"', pos + 1);
        if (end == std::string::npos) return "";
        return resp.substr(pos + 1, end - pos - 1);
    }

    std::string ResolveAny(const std::string& input) {
        std::string s = input;
        // trim
        while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.erase(s.begin());
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t'
            || s.back() == '\n' || s.back() == '\r'))
            s.pop_back();

        if (s.empty()) return "";

        // 1) Уже 64-bit
        if (IsSteamID64(s)) return s;

        // 2) STEAM_0:1:12345678
        if (s.rfind("STEAM_", 0) == 0) {
            std::string id64 = SteamIdToSteamID64(s);
            if (!id64.empty()) return id64;
        }

        // 3) [U:1:12345678]
        if (s.rfind("[U:1:", 0) == 0) {
            std::string id64 = SteamId3ToSteamID64(s);
            if (!id64.empty()) return id64;
        }

        // 4) URL: steamcommunity.com/profiles/76561198...
        {
            std::regex re(R"(steamcommunity\.com/profiles/(\d{17}))");
            std::smatch m;
            if (std::regex_search(s, m, re)) {
                return m[1].str();
            }
        }

        // 5) URL: steamcommunity.com/id/customname
        {
            std::regex re(R"(steamcommunity\.com/id/([^/\s?]+))");
            std::smatch m;
            if (std::regex_search(s, m, re)) {
                return ResolveVanityURL(m[1].str());
            }
        }

        // 6) Просто строка 17 цифр
        if (s.size() == 17) {
            bool allDigits = true;
            for (char c : s) if (c < '0' || c > '9') { allDigits = false; break; }
            if (allDigits) return s;
        }

        // 7) Vanity как fallback
        return ResolveVanityURL(s);
    }

    // ═════════════════════════════════════════════════════════════════
    //  JSON helper — простой поиск значения по ключу
    // ═════════════════════════════════════════════════════════════════
    static std::string JsonGetString(const std::string& json,
        const std::string& key)
    {
        std::string needle = "\"" + key + "\"";
        auto pos = json.find(needle);
        if (pos == std::string::npos) return "";
        pos = json.find(':', pos + needle.size());
        if (pos == std::string::npos) return "";
        pos = json.find('"', pos);
        if (pos == std::string::npos) return "";
        auto end = pos + 1;
        while (end < json.size()) {
            if (json[end] == '"' && json[end - 1] != '\\') break;
            end++;
        }
        return json.substr(pos + 1, end - pos - 1);
    }

    static long long JsonGetInt(const std::string& json,
        const std::string& key,
        long long def = 0)
    {
        std::string needle = "\"" + key + "\"";
        auto pos = json.find(needle);
        if (pos == std::string::npos) return def;
        pos = json.find(':', pos + needle.size());
        if (pos == std::string::npos) return def;
        pos++;
        while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) pos++;

        bool neg = false;
        if (pos < json.size() && json[pos] == '-') { neg = true; pos++; }

        long long val = 0;
        bool any = false;
        while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') {
            val = val * 10 + (json[pos] - '0');
            pos++; any = true;
        }
        if (!any) return def;
        return neg ? -val : val;
    }

    static bool JsonGetBool(const std::string& json,
        const std::string& key,
        bool def = false)
    {
        std::string needle = "\"" + key + "\"";
        auto pos = json.find(needle);
        if (pos == std::string::npos) return def;
        pos = json.find(':', pos + needle.size());
        if (pos == std::string::npos) return def;
        pos++;
        while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) pos++;

        if (json.compare(pos, 4, "true") == 0) return true;
        if (json.compare(pos, 5, "false") == 0) return false;
        return def;
    }

    // ═════════════════════════════════════════════════════════════════
    //  PROFILE API
    // ═════════════════════════════════════════════════════════════════
    PlayerSummary GetPlayerSummary(const std::string& steamId64) {
        PlayerSummary out;
        out.steamID64 = steamId64;

        if (steamId64.empty()) { out.error = "empty id"; return out; }

        std::string key = GetApiKey();
        if (key.empty()) { out.error = "no api key"; return out; }

        char url[512];
        snprintf(url, sizeof(url),
            "https://api.steampowered.com/ISteamUser/GetPlayerSummaries/v2/"
            "?key=%s&steamids=%s", key.c_str(), steamId64.c_str());

        std::string resp = HttpGet(url);
        if (resp.empty()) { out.error = "http failed"; return out; }

        // Проверяем наличие ошибки
        if (resp.find("\"players\":[]") != std::string::npos
            || resp.find("\"players\": []") != std::string::npos)
        {
            out.error = "profile not found";
            return out;
        }

        out.personaName = JsonGetString(resp, "personaname");
        out.realName = JsonGetString(resp, "realname");
        out.profileUrl = JsonGetString(resp, "profileurl");
        out.avatar = JsonGetString(resp, "avatar");
        out.avatarMedium = JsonGetString(resp, "avatarmedium");
        out.avatarFull = JsonGetString(resp, "avatarfull");
        out.countryCode = JsonGetString(resp, "loccountrycode");
        out.created = JsonGetInt(resp, "timecreated");
        out.communityVisibility = (int)JsonGetInt(resp, "communityvisibilitystate");
        out.personaState = (int)JsonGetInt(resp, "personastate");

        out.ok = !out.personaName.empty();

        if (!out.ok) out.error = "parse failed";
        else L("Loaded: " + out.personaName);

        return out;
    }

    Bans GetPlayerBans(const std::string& steamId64) {
        Bans out;
        if (steamId64.empty()) { out.error = "empty id"; return out; }

        std::string key = GetApiKey();
        if (key.empty()) { out.error = "no api key"; return out; }

        char url[512];
        snprintf(url, sizeof(url),
            "https://api.steampowered.com/ISteamUser/GetPlayerBans/v1/"
            "?key=%s&steamids=%s", key.c_str(), steamId64.c_str());

        std::string resp = HttpGet(url);
        if (resp.empty()) { out.error = "http failed"; return out; }

        out.vacBanned = JsonGetBool(resp, "VACBanned", false);
        out.numberOfVacBans = (int)JsonGetInt(resp, "NumberOfVACBans", 0);
        out.daysSinceLastBan = (int)JsonGetInt(resp, "DaysSinceLastBan", 0);
        out.numberOfGameBans = (int)JsonGetInt(resp, "NumberOfGameBans", 0);
        out.communityBanned = JsonGetBool(resp, "CommunityBanned", false);
        out.economyBan = JsonGetBool(resp, "EconomyBan", false);

        out.ok = true;
        return out;
    }

    PlayerSummary LoadProfileCached(const std::string& steamId64,
        Bans& outBans)
    {
        DWORD now = GetTickCount();

        {
            std::lock_guard<std::mutex> lk(s_cacheMutex);
            auto it = s_profileCache.find(steamId64);
            if (it != s_profileCache.end()
                && (now - it->second.timestamp) < CACHE_TTL)
            {
                outBans = it->second.bans;
                return it->second.summary;
            }
        }

        PlayerSummary sum = GetPlayerSummary(steamId64);
        Bans bans = GetPlayerBans(steamId64);

        if (sum.ok) {
            std::lock_guard<std::mutex> lk(s_cacheMutex);
            CacheEntry e;
            e.summary = sum;
            e.bans = bans;
            e.timestamp = now;
            s_profileCache[steamId64] = e;
        }

        outBans = bans;
        return sum;
    }

    PlayerSummary GetCachedSummary() {
        std::lock_guard<std::mutex> lk(s_cacheMutex);
        return s_cachedSummary;
    }

    void SetCachedSummary(const PlayerSummary& s) {
        std::lock_guard<std::mutex> lk(s_cacheMutex);
        s_cachedSummary = s;
    }

    void ClearCache() {
        std::lock_guard<std::mutex> lk(s_cacheMutex);
        s_profileCache.clear();
        s_cachedSummary = PlayerSummary{};
    }

    // ═════════════════════════════════════════════════════════════════
    //  AVATAR → ImGui texture
    // ═════════════════════════════════════════════════════════════════
    ImTextureID LoadAvatarTexture(const std::string& url) {
        if (url.empty()) return 0;

        // проверяем кэш
        {
            std::lock_guard<std::mutex> lk(s_avatarMutex);
            auto it = s_avatarCache.find(url);
            if (it != s_avatarCache.end()) return it->second;
        }

        // скачиваем
        std::vector<uint8_t> bytes = HttpGetBinary(url);
        if (bytes.empty()) {
            L("Avatar download failed: " + url);
            return 0;
        }

        // Здесь должен быть вызов твоего TextureLoader
        // Например:
        // ImTextureID tex = TextureLoader::LoadTextureFromMemory(bytes.data(), bytes.size());
        //
        // Если у тебя TextureLoader умеет создавать текстуру из файла —
        // сохрани во временный файл и загрузи:
        std::string tempPath = Assets::Path("cache\\avatar_tmp.png");
        // Создаём папку cache
        CreateDirectoryA(Assets::Path("cache").c_str(), nullptr);

        FILE* f = nullptr;
        fopen_s(&f, tempPath.c_str(), "wb");
        if (!f) return 0;
        fwrite(bytes.data(), 1, bytes.size(), f);
        fclose(f);

        // Заглушка: возвращаем 0, если TextureLoader не подключён.
        // Замени на реальный вызов:
        // ImTextureID tex = TextureLoader::LoadTexture(tempPath.c_str());
        ImTextureID tex = 0;
        (void)tex;

        // Для тестов — можно вернуть 0, и Watermark нарисует fallback.
        // Когда подключишь TextureLoader — просто раскомментируй строку выше.

        // кэшируем
        {
            std::lock_guard<std::mutex> lk(s_avatarMutex);
            s_avatarCache[url] = tex;
        }
        return tex;
    }

    void FreeAvatarTextures() {
        std::lock_guard<std::mutex> lk(s_avatarMutex);
        // Если у тебя есть TextureLoader::Release — вызови здесь
        s_avatarCache.clear();
    }

} // namespace SteamLogin