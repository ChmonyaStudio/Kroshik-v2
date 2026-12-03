// ConfigJSON.cpp — Kroshik v3
#include "ConfigJSON.h"
#include "Menu.h"
#include "MenuNav.h"
#include "MenuAnim.h"
#include "MenuLang.h"
#include "Assets.h"
#include "../nlohmann/json.hpp"
#include <Windows.h>
#include <fstream>
#include <filesystem>
#include <cstdio>

extern void Log(const char* text);

namespace Menu {
    namespace ConfigJSON {

        using json = nlohmann::json;
        namespace fs = std::filesystem;

        Settings g_settings;

        static std::string s_current = "default";
        static bool  s_dirty = false;
        static float s_dirtyTime = 0.f;

        static std::string ConfigsDir() {
            std::string dir = Assets::Path("configs/");
            if (!fs::exists(dir)) {
                try { fs::create_directories(dir); }
                catch (...) {}
            }
            return dir;
        }

        static std::string PathOf(const std::string& name) {
            return ConfigsDir() + name + ".json";
        }

        // ═══════════════════════════════════════════════════════════════
        //  SERIALIZE
        // ═══════════════════════════════════════════════════════════════
        static json Serialize() {
            json j;
            j["_meta"] = { {"version", 3}, {"build", 2026} };

            // ── UI
            {
                auto& u = j["ui"];
                u["theme"] = UI::theme;
                u["showHeader"] = UI::showHeader;
                u["showFooter"] = UI::showFooter;
                u["animatedOpen"] = UI::animatedOpen;
                u["compactMode"] = UI::compactMode;
                u["showPreview"] = UI::showPreview;
                u["contentFade"] = UI::contentFade;
                u["fontSize"] = UI::fontSize;
            }
            // ── Anim
            j["anim"] = {
                {"enabled", Anim::g_enabled},
                {"preset",  Anim::g_preset }
            };
            // ── Lang
            j["lang"]["index"] = (int)Lang::GetLanguage();

            // ── Features
            auto& f = j["features"];
            {
                auto& h = f["hvh"];
                h["enabled"] = HvH::Enabled;
                h["silent"] = HvH::Silent;
                h["autofire"] = HvH::AutoFire;
                h["autowall"] = HvH::AutoWall;
                h["fov"] = HvH::Fov;
                h["aimkey"] = HvH::AimKey;
                h["hitchance"] = HvH::Hitchance;
                h["mindmg"] = HvH::MinDamage;
                h["headscale"] = HvH::HeadScale;
                h["bodyscale"] = HvH::BodyScale;
                h["head"] = HvH::HitboxHead;
                h["chest"] = HvH::HitboxChest;
                h["stomach"] = HvH::HitboxStomach;
                h["pelvis"] = HvH::HitboxPelvis;
            }
            {
                auto& l = f["legit"];
                l["enabled"] = Legit::Enabled;
                l["autofire"] = Legit::AutoFire;
                l["vis"] = Legit::VisibleCheck;
                l["team"] = Legit::TeamCheck;
                l["aimkey"] = Legit::AimKey;
                l["fov"] = Legit::Fov;
                l["smooth"] = Legit::Smooth;
                l["humanize"] = Legit::Humanize;
                l["rcs"] = Legit::RCS;
                l["trigger"] = Legit::Triggerbot;
                l["trgkey"] = Legit::TriggerKey;
                l["trgdelay"] = Legit::TriggerDelay;
                l["trgfov"] = Legit::TriggerFov;
            }
            {
                auto& a = f["antiaim"];
                a["enabled"] = AntiAim::Enabled;
                a["pitch"] = AntiAim::PitchMode;
                a["yaw"] = AntiAim::YawBase;
                a["yawadd"] = AntiAim::YawAdd;
                a["jitter"] = AntiAim::Jitter;
                a["jrange"] = AntiAim::JitterRange;
                a["desync"] = AntiAim::Desync;
                a["damt"] = AntiAim::DesyncAmount;
                a["fakelag"] = AntiAim::FakeLag;
                a["flag"] = AntiAim::FakeLagAmount;
            }
            {
                auto& e = f["esp"];
                e["enabled"] = ESP::Enabled;
                e["team"] = ESP::TeamCheck;
                e["visonly"] = ESP::VisibleOnly;
                e["unlim"] = ESP::UnlimitedDistance;
                e["maxdist"] = ESP::MaxDistance;
                e["box"] = ESP::Box;
                e["boxstyle"] = ESP::BoxStyle;
                e["boxth"] = ESP::BoxThickness;
                e["boxround"] = ESP::BoxRounding;
                e["boxalpha"] = ESP::BoxAlpha;
                e["boxfill"] = ESP::BoxFill;
                e["boxfillc"] = { ESP::BoxFillColor[0], ESP::BoxFillColor[1], ESP::BoxFillColor[2], ESP::BoxFillColor[3] };
                e["boxglow"] = ESP::BoxGlow;
                e["boxgc"] = { ESP::BoxColor[0], ESP::BoxColor[1], ESP::BoxColor[2], ESP::BoxColor[3] };
                e["health"] = ESP::Health;
                e["armor"] = ESP::Armor;
                e["name"] = ESP::Name;
                e["weapon"] = ESP::Weapon;
                e["ammo"] = ESP::Ammo;
                e["distance"] = ESP::Distance;
                e["headdot"] = ESP::HeadDot;
                e["skeleton"] = ESP::Skeleton;
                e["glow"] = ESP::Glow;
                e["glowc"] = { ESP::GlowColor[0], ESP::GlowColor[1], ESP::GlowColor[2], ESP::GlowColor[3] };
            }
            {
                auto& w = f["world"];
                w["enabled"] = World::Enabled;
                w["fullbright"] = World::FullBright;
                w["fbamt"] = World::FullBrightAmount;
                w["nosmoke"] = World::NoSmoke;
                w["noflash"] = World::NoFlash;
                w["fog"] = World::CustomFog;
                w["fogr"] = World::FogR;
                w["fogg"] = World::FogG;
                w["fogb"] = World::FogB;
            }
            {
                auto& m = f["misc"];
                m["bhop"] = Misc::BunnyHop;
                m["astrafe"] = Misc::AutoStrafe;
                m["edge"] = Misc::EdgeJump;
                m["edgekey"] = Misc::EdgeJumpKey;
                m["tpdist"] = Misc::ThirdPersonDist;
                m["tpkey"] = Misc::ThirdPersonKey;
                m["fov"] = Misc::FieldOfView;
                m["hitsound"] = Misc::HitSound;
                m["hsvol"] = Misc::HitSoundVolume;
            }

            // ── Keybinds
            {
                auto& k = j["keybinds"];
                k["menu"] = Menu::Settings::MenuKey;
                k["panic"] = Menu::Settings::PanicKey;
            }
            return j;
        }

        // ═══════════════════════════════════════════════════════════════
        //  DESERIALIZE
        // ═══════════════════════════════════════════════════════════════
        static void Deserialize(const json& j) {
            // ── UI
            if (j.contains("ui")) {
                auto& u = j["ui"];
                if (u.contains("theme"))        UI::theme = u["theme"].get<int>();
                if (u.contains("showHeader"))   UI::showHeader = u["showHeader"];
                if (u.contains("showFooter"))   UI::showFooter = u["showFooter"];
                if (u.contains("animatedOpen")) UI::animatedOpen = u["animatedOpen"];
                if (u.contains("compactMode"))  UI::compactMode = u["compactMode"];
                if (u.contains("showPreview"))  UI::showPreview = u["showPreview"];
                if (u.contains("contentFade"))  UI::contentFade = u["contentFade"];
                if (u.contains("fontSize"))     UI::fontSize = u["fontSize"];
            }
            // ── Anim
            if (j.contains("anim")) {
                auto& a = j["anim"];
                if (a.contains("enabled")) Anim::g_enabled = a["enabled"];
                if (a.contains("preset"))  Anim::g_preset = a["preset"];
            }
            // ── Lang
            if (j.contains("lang") && j["lang"].contains("index")) {
                int idx = j["lang"]["index"].get<int>();
                if (idx >= 0 && idx < Lang::LANG_COUNT)
                    Lang::SetLanguage((Lang::Language)idx);
            }
            // ── Features
            if (j.contains("features")) {
                auto& f = j["features"];
                if (f.contains("hvh")) {
                    auto& h = f["hvh"];
                    HvH::Enabled = h.value("enabled", HvH::Enabled);
                    HvH::Silent = h.value("silent", HvH::Silent);
                    HvH::AutoFire = h.value("autofire", HvH::AutoFire);
                    HvH::AutoWall = h.value("autowall", HvH::AutoWall);
                    HvH::Fov = h.value("fov", HvH::Fov);
                    HvH::AimKey = h.value("aimkey", HvH::AimKey);
                    HvH::Hitchance = h.value("hitchance", HvH::Hitchance);
                    HvH::MinDamage = h.value("mindmg", HvH::MinDamage);
                    HvH::HeadScale = h.value("headscale", HvH::HeadScale);
                    HvH::BodyScale = h.value("bodyscale", HvH::BodyScale);
                    HvH::HitboxHead = h.value("head", HvH::HitboxHead);
                    HvH::HitboxChest = h.value("chest", HvH::HitboxChest);
                    HvH::HitboxStomach = h.value("stomach", HvH::HitboxStomach);
                    HvH::HitboxPelvis = h.value("pelvis", HvH::HitboxPelvis);
                }
                if (f.contains("legit")) {
                    auto& l = f["legit"];
                    Legit::Enabled = l.value("enabled", Legit::Enabled);
                    Legit::AutoFire = l.value("autofire", Legit::AutoFire);
                    Legit::VisibleCheck = l.value("vis", Legit::VisibleCheck);
                    Legit::TeamCheck = l.value("team", Legit::TeamCheck);
                    Legit::AimKey = l.value("aimkey", Legit::AimKey);
                    Legit::Fov = l.value("fov", Legit::Fov);
                    Legit::Smooth = l.value("smooth", Legit::Smooth);
                    Legit::Humanize = l.value("humanize", Legit::Humanize);
                    Legit::RCS = l.value("rcs", Legit::RCS);
                    Legit::Triggerbot = l.value("trigger", Legit::Triggerbot);
                    Legit::TriggerKey = l.value("trgkey", Legit::TriggerKey);
                    Legit::TriggerDelay = l.value("trgdelay", Legit::TriggerDelay);
                    Legit::TriggerFov = l.value("trgfov", Legit::TriggerFov);
                }
                if (f.contains("antiaim")) {
                    auto& a = f["antiaim"];
                    AntiAim::Enabled = a.value("enabled", AntiAim::Enabled);
                    AntiAim::PitchMode = a.value("pitch", AntiAim::PitchMode);
                    AntiAim::YawBase = a.value("yaw", AntiAim::YawBase);
                    AntiAim::YawAdd = a.value("yawadd", AntiAim::YawAdd);
                    AntiAim::Jitter = a.value("jitter", AntiAim::Jitter);
                    AntiAim::JitterRange = a.value("jrange", AntiAim::JitterRange);
                    AntiAim::Desync = a.value("desync", AntiAim::Desync);
                    AntiAim::DesyncAmount = a.value("damt", AntiAim::DesyncAmount);
                    AntiAim::FakeLag = a.value("fakelag", AntiAim::FakeLag);
                    AntiAim::FakeLagAmount = a.value("flag", AntiAim::FakeLagAmount);
                }
                if (f.contains("esp")) {
                    auto& e = f["esp"];
                    ESP::Enabled = e.value("enabled", ESP::Enabled);
                    ESP::TeamCheck = e.value("team", ESP::TeamCheck);
                    ESP::VisibleOnly = e.value("visonly", ESP::VisibleOnly);
                    ESP::UnlimitedDistance = e.value("unlim", ESP::UnlimitedDistance);
                    ESP::MaxDistance = e.value("maxdist", ESP::MaxDistance);
                    ESP::Box = e.value("box", ESP::Box);
                    ESP::BoxStyle = e.value("boxstyle", ESP::BoxStyle);
                    ESP::BoxThickness = e.value("boxth", ESP::BoxThickness);
                    ESP::BoxRounding = e.value("boxround", ESP::BoxRounding);
                    ESP::BoxAlpha = e.value("boxalpha", ESP::BoxAlpha);
                    ESP::BoxFill = e.value("boxfill", ESP::BoxFill);
                    ESP::BoxGlow = e.value("boxglow", ESP::BoxGlow);
                    ESP::Health = e.value("health", ESP::Health);
                    ESP::Armor = e.value("armor", ESP::Armor);
                    ESP::Name = e.value("name", ESP::Name);
                    ESP::Weapon = e.value("weapon", ESP::Weapon);
                    ESP::Ammo = e.value("ammo", ESP::Ammo);
                    ESP::Distance = e.value("distance", ESP::Distance);
                    ESP::HeadDot = e.value("headdot", ESP::HeadDot);
                    ESP::Skeleton = e.value("skeleton", ESP::Skeleton);
                    ESP::Glow = e.value("glow", ESP::Glow);

                    auto readCol = [](const json& arr, float out[4]) {
                        if (arr.is_array() && arr.size() == 4)
                            for (int i = 0; i < 4; ++i) out[i] = arr[i].get<float>();
                        };
                    if (e.contains("boxfillc")) readCol(e["boxfillc"], ESP::BoxFillColor);
                    if (e.contains("boxgc"))    readCol(e["boxgc"], ESP::BoxColor);
                    if (e.contains("glowc"))    readCol(e["glowc"], ESP::GlowColor);
                }
                if (f.contains("world")) {
                    auto& w = f["world"];
                    World::Enabled = w.value("enabled", World::Enabled);
                    World::FullBright = w.value("fullbright", World::FullBright);
                    World::FullBrightAmount = w.value("fbamt", World::FullBrightAmount);
                    World::NoSmoke = w.value("nosmoke", World::NoSmoke);
                    World::NoFlash = w.value("noflash", World::NoFlash);
                    World::CustomFog = w.value("fog", World::CustomFog);
                    World::FogR = w.value("fogr", World::FogR);
                    World::FogG = w.value("fogg", World::FogG);
                    World::FogB = w.value("fogb", World::FogB);
                }
                if (f.contains("misc")) {
                    auto& m = f["misc"];
                    Misc::BunnyHop = m.value("bhop", Misc::BunnyHop);
                    Misc::AutoStrafe = m.value("astrafe", Misc::AutoStrafe);
                    Misc::EdgeJump = m.value("edge", Misc::EdgeJump);
                    Misc::EdgeJumpKey = m.value("edgekey", Misc::EdgeJumpKey);
                    Misc::ThirdPersonDist = m.value("tpdist", Misc::ThirdPersonDist);
                    Misc::ThirdPersonKey = m.value("tpkey", Misc::ThirdPersonKey);
                    Misc::FieldOfView = m.value("fov", Misc::FieldOfView);
                    Misc::HitSound = m.value("hitsound", Misc::HitSound);
                    Misc::HitSoundVolume = m.value("hsvol", Misc::HitSoundVolume);
                }
            }
            if (j.contains("keybinds")) {
                auto& k = j["keybinds"];
                Menu::Settings::MenuKey = k.value("menu", Menu::Settings::MenuKey);
                Menu::Settings::PanicKey = k.value("panic", Menu::Settings::PanicKey);
            }
        }

        // ═══════════════════════════════════════════════════════════════
        //  PUBLIC
        // ═══════════════════════════════════════════════════════════════
        void Init() {
            if (g_settings.loadOnStartup)
                LoadCurrent();
        }

        void SaveCurrent() { SaveAs(s_current); }

        bool SaveAs(const std::string& name) {
            if (name.empty()) return false;
            std::string path = PathOf(name);
            // backup
            if (fs::exists(path)) {
                std::string bak = path + ".bak";
                try { fs::copy_file(path, bak, fs::copy_options::overwrite_existing); }
                catch (...) {}
            }
            try {
                json j = Serialize();
                std::ofstream f(path);
                f << j.dump(4);
                s_current = name;
                s_dirty = false;
                s_dirtyTime = 0.f;
                char buf[256];
                snprintf(buf, sizeof(buf), "[Config] Saved: %s", path.c_str());
                Log(buf);
                return true;
            }
            catch (const std::exception& e) {
                char buf[512];
                snprintf(buf, sizeof(buf), "[Config] Save failed: %s", e.what());
                Log(buf);
                return false;
            }
        }

        bool Load(const std::string& name) {
            std::string path = PathOf(name);
            std::ifstream f(path);
            if (!f.is_open()) return false;
            try {
                json j; f >> j;
                Deserialize(j);
                s_current = name;
                char buf[256];
                snprintf(buf, sizeof(buf), "[Config] Loaded: %s", path.c_str());
                Log(buf);
                return true;
            }
            catch (const std::exception& e) {
                char buf[512];
                snprintf(buf, sizeof(buf), "[Config] Load failed: %s", e.what());
                Log(buf);
                return false;
            }
        }
        void LoadCurrent() { Load(s_current); }

        bool Delete(const std::string& name) {
            try { return fs::remove(PathOf(name)); }
            catch (...) { return false; }
        }
        bool Exists(const std::string& name) {
            return fs::exists(PathOf(name));
        }

        std::vector<std::string> ListProfiles() {
            std::vector<std::string> out;
            try {
                for (auto& e : fs::directory_iterator(ConfigsDir())) {
                    if (e.path().extension() == ".json")
                        out.push_back(e.path().stem().string());
                }
            }
            catch (...) {}
            return out;
        }

        const std::string& CurrentProfile() { return s_current; }
        void SetCurrentProfile(const std::string& name) { s_current = name; }

        bool ExportToClipboard() {
            try {
                json j = Serialize();
                std::string s = j.dump(4);
                if (OpenClipboard(nullptr)) {
                    EmptyClipboard();
                    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, s.size() + 1);
                    if (hMem) {
                        memcpy(GlobalLock(hMem), s.c_str(), s.size() + 1);
                        GlobalUnlock(hMem);
                        SetClipboardData(CF_TEXT, hMem);
                    }
                    CloseClipboard();
                    return true;
                }
            }
            catch (...) {}
            return false;
        }

        bool ImportFromClipboard() {
            try {
                if (!OpenClipboard(nullptr)) return false;
                HANDLE h = GetClipboardData(CF_TEXT);
                if (!h) { CloseClipboard(); return false; }
                const char* txt = (const char*)GlobalLock(h);
                if (!txt) { CloseClipboard(); return false; }
                json j = json::parse(txt);
                GlobalUnlock(h);
                CloseClipboard();
                Deserialize(j);
                return true;
            }
            catch (...) { return false; }
        }

        void TickAutoSave(float dt) {
            if (!g_settings.autoSaveOnChange) return;
            // TODO: hook в сеттеры — сейчас просто раз в delay
            s_dirtyTime += dt;
            if (s_dirty && s_dirtyTime > g_settings.autoSaveDelay) {
                SaveCurrent();
                s_dirty = false;
                s_dirtyTime = 0.f;
            }
        }

        void OnExit() {
            if (g_settings.autoSaveOnExit) SaveCurrent();
        }

    } // namespace ConfigJSON
} // namespace Menu