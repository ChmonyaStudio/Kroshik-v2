// Assets.h — единая точка для путей к ресурсам
// Все ресурсы берутся ТОЛЬКО из C:\kroshikv2\assets\
//
// Переопределить корень можно переменной окружения KROSHIK_ASSETS
#pragma once
#include <string>
#include <Windows.h>

namespace Assets {

    // =====================================================================
    //  ROOT
    // =====================================================================
    inline const std::string& RootDir() {
        static std::string s_root;
        if (s_root.empty()) {
            char env[MAX_PATH] = { 0 };
            DWORD n = GetEnvironmentVariableA("KROSHIK_ASSETS", env, MAX_PATH);
            if (n > 0 && n < MAX_PATH) {
                s_root = env;
                if (!s_root.empty() && s_root.back() != '\\' && s_root.back() != '/')
                    s_root += '\\';
            }
            else {
                s_root = "C:\\kroshikv2\\assets\\";
            }
        }
        return s_root;
    }

    // =====================================================================
    //  HELPERS
    // =====================================================================
    inline std::string Path(const std::string& rel) {
        return RootDir() + rel;
    }

    inline bool Exists(const std::string& rel) {
        return GetFileAttributesA(Path(rel).c_str()) != INVALID_FILE_ATTRIBUTES;
    }

    // =====================================================================
    //  FONTS
    // =====================================================================
    namespace Fonts {
        inline std::string Main() { return Path("fonts\\kroshikv2.ttf"); }
        inline std::string FontAwesome() { return Path("fonts\\fa-solid-900.ttf"); }
    }

    // =====================================================================
    //  ICONS  (относительные пути, используются в Menu::IconCache)
    // =====================================================================
    namespace Icons {
        inline const char* Logo = "icons\\logo.png";
        inline const char* Visuals = "icons\\visuals_icon.png";
        inline const char* Rage = "icons\\ragebot_icon.png";
        inline const char* Misc = "icons\\misc_icon.png";
        inline const char* Settings = "icons\\settings_icon.png";
        inline const char* Skins = "icons\\skins_icon.png";
        inline const char* Scripts = "icons\\scripts_icon.png";
        inline const char* Profile = "icons\\profile.png";
        inline const char* Eye = "icons\\eye.png";
        inline const char* Footsteps = "icons\\footsteps.png";
        inline const char* Info = "icons\\info.png";
        inline const char* Hotkeys = "icons\\hotkeys_icon.png";
        inline const char* Buy = "icons\\buy.png";
        inline const char* Save = "icons\\save.png";
        inline const char* Load = "icons\\load.png";
        inline const char* Delete = "icons\\delete.png";
        inline const char* Share = "icons\\share.png";
        inline const char* More = "icons\\more.png";
        inline const char* Error = "icons\\error.png";
        inline const char* Miss = "icons\\miss.png";
        inline const char* Hit = "icons\\hit.png";

        inline const char* Ru = "icons\\ru.png";
        inline const char* En = "icons\\en.png";
        inline const char* Uk = "icons\\uk.png";
        inline const char* Tr = "icons\\tr.png";
    }

    // =====================================================================
    //  SOUNDS
    // =====================================================================
    namespace Sounds {
        inline std::string Notify() { return Path("sounds\\notify.wav"); }
        inline std::string Kill1() { return Path("sounds\\1.wav"); }
        inline std::string Kill2() { return Path("sounds\\2.wav"); }
        inline std::string Kill3() { return Path("sounds\\3.wav"); }
        inline std::string Custom(const std::string& rel) { return Path(rel); }
    }

    // =====================================================================
    //  MODELS
    // =====================================================================
    namespace Models {
        inline std::string AgentSTL() { return Path("models\\cs-agent.stl"); }
        inline std::string AgentAlt() { return Path("models\\agent.stl"); }
    }

    // =====================================================================
    //  LANG  (файлы локализации — в папке assets\lang\)
    // =====================================================================
    namespace Lang {
        inline std::string EN() { return Path("lang\\en.json"); }
        inline std::string RU() { return Path("lang\\ru.json"); }
        inline std::string TR() { return Path("lang\\tr.json"); }
        inline std::string UK() { return Path("lang\\uk.json"); }
    }

    // =====================================================================
    //  DATA
    // =====================================================================
    namespace Data {
        inline std::string Grenades() { return Path("data\\grenades.json"); }
    }

} // namespace Assets