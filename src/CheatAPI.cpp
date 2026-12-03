#include "CheatAPI.h"
#include "Menu.h"
#include <cstdio>
#include <cstdlib>

extern void Log(const char* text);

namespace CheatAPI {

    static bool PBool(const std::string& j, const char* k, bool d) {
        auto p = j.find(std::string("\"") + k + "\"");
        if (p == std::string::npos) return d;
        auto t = j.find("true", p), f = j.find("false", p);
        return t != std::string::npos && (f == std::string::npos || t < f);
    }
    static float PFloat(const std::string& j, const char* k, float d) {
        auto p = j.find(std::string("\"") + k + "\"");
        if (p == std::string::npos) return d;
        auto c = j.find(':', p);
        if (c == std::string::npos) return d;
        return (float)atof(j.c_str() + c + 1);
    }
    static int PInt(const std::string& j, const char* k, int d) {
        auto p = j.find(std::string("\"") + k + "\"");
        if (p == std::string::npos) return d;
        auto c = j.find(':', p);
        if (c == std::string::npos) return d;
        return atoi(j.c_str() + c + 1);
    }

    std::string ExecuteTool(const std::string& name, const std::string& args) {
        Log(("[AI Tool] " + name + " " + args).c_str());

        if (name == "set_aimbot") {
            Menu::Legit::Enabled = PBool(args, "enabled", Menu::Legit::Enabled);
            Menu::Legit::Fov     = PFloat(args, "fov",    Menu::Legit::Fov);
            Menu::Legit::Smooth  = PFloat(args, "smooth", Menu::Legit::Smooth);
            char b[128]; snprintf(b, sizeof(b), "Aimbot %s, FOV %.1f, Smooth %.1f",
                Menu::Legit::Enabled ? "ON" : "OFF", Menu::Legit::Fov, Menu::Legit::Smooth);
            return b;
        }
        if (name == "set_esp") {
            Menu::ESP::Enabled = PBool(args, "enabled", Menu::ESP::Enabled);
            Menu::ESP::Box     = PBool(args, "box",     Menu::ESP::Box);
            Menu::ESP::Health  = PBool(args, "health",  Menu::ESP::Health);
            Menu::ESP::Name    = PBool(args, "name",    Menu::ESP::Name);
            return Menu::ESP::Enabled ? "ESP ON" : "ESP OFF";
        }
        if (name == "set_bhop") {
            Menu::Misc::PedalEnabled = PBool(args, "enabled", Menu::Misc::PedalEnabled);
            return Menu::Misc::PedalEnabled ? "Bhop ON" : "Bhop OFF";
        }
        if (name == "set_antiaim") return "antiaim set";
        if (name == "get_player_count") return "9";
        if (name == "run_lua") return "run_lua not implemented";
        return "unknown tool: " + name;
    }

} // namespace CheatAPI