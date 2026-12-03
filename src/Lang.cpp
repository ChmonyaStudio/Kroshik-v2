// Lang.cpp
#include "Lang.h"
#include "Assets.h"
#include <Windows.h>
#include <fstream>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>

// ⚠️ Требует nlohmann/json.hpp в проекте
#include "nlohmann/json.hpp"
using json = nlohmann::json;

extern void Log(const char* text);

namespace Lang {

    // =====================================================================
    //  STATE
    // =====================================================================
    static Language s_current = Language::EN;

    // Для каждого языка — map: "English Key" → "Translated string"
    static std::unordered_map<std::string, std::string>
        s_tables[static_cast<int>(Language::COUNT)];

    static bool s_initialized = false;

    // =====================================================================
    //  Имена файлов для каждого языка (относительно assets\lang\)
    // =====================================================================
    static const char* s_files[] = {
        "lang\\en.json",
        "lang\\ru.json",
        "lang\\tr.json",
        "lang\\uk.json",
    };

    // =====================================================================
    //  Имена языков для UI
    // =====================================================================
    static const char* s_names[] = {
        "English",
        "Русский",
        "Türkçe",
        "Українська",
    };

    // =====================================================================
    //  Загрузить один язык
    // =====================================================================
    static bool LoadLanguage(Language lang) {
        int idx = static_cast<int>(lang);
        if (idx < 0 || idx >= (int)Language::COUNT) return false;

        std::string path = Assets::Path(s_files[idx]);

        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) {
            char buf[MAX_PATH + 64];
            snprintf(buf, sizeof(buf), "[Lang] Can't open: %s", path.c_str());
            Log(buf);
            return false;
        }

        try {
            json j;
            file >> j;

            if (!j.is_object()) {
                Log("[Lang] JSON is not an object");
                return false;
            }

            s_tables[idx].clear();
            s_tables[idx].reserve(j.size());

            for (auto& [key, value] : j.items()) {
                if (key == "_comment") continue;
                if (!value.is_string()) continue;
                s_tables[idx][key] = value.get<std::string>();
            }

            char buf[128];
            snprintf(buf, sizeof(buf), "[Lang] Loaded %s: %zu entries",
                s_files[idx], s_tables[idx].size());
            Log(buf);
            return true;
        }
        catch (const std::exception& e) {
            char buf[256];
            snprintf(buf, sizeof(buf), "[Lang] JSON parse error in %s: %s",
                s_files[idx], e.what());
            Log(buf);
            return false;
        }
    }

    // =====================================================================
    //  PUBLIC: Init
    // =====================================================================
    void Init() {
        if (s_initialized) return;
        s_initialized = true;

        Log("[Lang] Init");

        for (int i = 0; i < (int)Language::COUNT; i++) {
            LoadLanguage(static_cast<Language>(i));
        }

        s_current = DetectSystemLanguage();

        char buf[64];
        snprintf(buf, sizeof(buf), "[Lang] Current: %s", s_names[(int)s_current]);
        Log(buf);
    }

    // =====================================================================
    //  PUBLIC: SetLanguage / GetLanguage
    // =====================================================================
    void SetLanguage(Language lang) {
        if (lang >= Language::COUNT) return;
        s_current = lang;

        char buf[64];
        snprintf(buf, sizeof(buf), "[Lang] Switched to %s", s_names[(int)lang]);
        Log(buf);
    }

    Language GetLanguage() {
        return s_current;
    }

    // =====================================================================
    //  PUBLIC: Get
    // =====================================================================
    const char* Get(const char* key) {
        if (!key) return "";

        int idx = (int)s_current;
        auto& table = s_tables[idx];

        auto it = table.find(key);
        if (it != table.end()) {
            return it->second.c_str();
        }

        // Фоллбэк на английский
        auto& enTable = s_tables[(int)Language::EN];
        auto itEn = enTable.find(key);
        if (itEn != enTable.end()) {
            return itEn->second.c_str();
        }

        // Фоллбэк — вернуть сам key
        return key;
    }

    // =====================================================================
    //  PUBLIC: GetLanguageName
    // =====================================================================
    const char* GetLanguageName(Language lang) {
        int idx = (int)lang;
        if (idx < 0 || idx >= (int)Language::COUNT) return "?";
        return s_names[idx];
    }

    // =====================================================================
    //  PUBLIC: DetectSystemLanguage
    // =====================================================================
    Language DetectSystemLanguage() {
        LANGID langId = GetUserDefaultUILanguage();
        int primary = langId & 0xFF;

        switch (primary) {
        case 0x19: return Language::RU;   // LANG_RUSSIAN
        case 0x1F: return Language::TR;   // LANG_TURKISH
        case 0x22: return Language::UK;   // LANG_UKRAINIAN
        default:   return Language::EN;
        }
    }

} // namespace Lang