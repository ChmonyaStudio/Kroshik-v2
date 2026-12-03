// MenuLang.cpp — Kroshik v3
#include "MenuLang.h"
#include "Assets.h"
#include "../nlohmann/json.hpp"
#include <Windows.h>
#include <fstream>
#include <cstdio>
#include <cctype>

extern void Log(const char* text);

namespace Menu {
    namespace Lang {

        using json = nlohmann::json;

        static Language       s_current = LANG_EN;
        static std::unordered_map<std::string, std::string> s_strings[LANG_COUNT];

        static const char* kCodes[LANG_COUNT] = { "en", "ru", "uk", "tr", "zh" };
        static const char* kNames[LANG_COUNT] = { "English", "Русский", "Українська", "Türkçe", "中文" };

        // Built-in English fallback. The external JSON files stay the source of
        // truth, but every key the rebuilt interface uses resolves to readable
        // text even when a translation file is missing or outdated.
        static const std::unordered_map<std::string, const char*> kBuiltin = {
            // ── pages ──
            { "page.home", "Home" }, { "page.appearance", "Appearance" },
            { "page.credits", "Credits" }, { "page.scripts", "Scripts" },
            { "page.esp_layout", "ESP Layout" }, { "page.hud", "HUD" },
            { "page.wip", "In development" }, { "page.soon", "Coming soon" },
            // ── categories ──
            { "cat.extra", "Extras" },
            // ── sidebar ──
            { "sidebar.navigation", "NAVIGATION" }, { "sidebar.pinned", "PINNED" },
            { "sidebar.search", "Search..." }, { "sidebar.recents", "RECENT" },
            { "sidebar.hotkey", "CTRL+K" },
            { "sidebar.expand", "Expand sidebar" }, { "sidebar.collapse", "Collapse sidebar" },
            { "sidebar.profile", "Profile" }, { "sidebar.settings", "Settings" },
            { "sidebar.drag", "Drag to any side to dock" },
            // ── appearance ──
            { "appearance.kicker", "CUSTOMISE" }, { "appearance.title", "Appearance" },
            { "appearance.subtitle", "Geometry, glass and motion — live." },
            { "section.layout", "Layout" }, { "section.sidebar", "Sidebar" },
            { "section.interface", "Interface" }, { "section.atmosphere", "Atmosphere" },
            { "section.motion", "Motion" }, { "section.geometry", "Geometry" },
            { "section.glass", "Glass & atmosphere" }, { "section.shell", "Shell" },
            { "section.about", "About" },
            // ── labels ──
            { "label.window_radius", "Window radius" }, { "label.card_radius", "Card radius" },
            { "label.control_radius", "Control radius" }, { "label.ui_scale", "UI scale" },
            { "label.font_scale", "Font scale" }, { "label.density", "Density" },
            { "label.padding", "Padding" }, { "label.content_max_width", "Content max width" },
            { "label.panel_opacity", "Panel opacity" }, { "label.glass_alpha", "Glass alpha" },
            { "label.aurora", "Aurora intensity" }, { "label.grain", "Grain intensity" },
            { "label.glow", "Glow intensity" }, { "label.vignette", "Vignette" },
            { "label.background_grid", "Background grid" }, { "label.reduce_motion", "Reduce motion" },
            { "label.show_header", "Titlebar" }, { "label.show_footer", "Footer" },
            { "label.show_breadcrumb", "Breadcrumb" }, { "label.show_status", "Status pill" },
            { "label.show_search", "Search button" }, { "label.show_tooltips", "Tooltips" },
            { "label.show_pin_buttons", "Pin buttons" }, { "label.show_preview", "Live preview" },
            { "label.show_page_badges", "Page badges" }, { "label.compact_mode", "Compact mode" },
            { "label.animated_open", "Animated open" }, { "label.anim_preset", "Animation preset" },
            { "label.anim_speed", "Animation speed" }, { "label.grid_columns", "Grid columns" },
            { "label.background", "Background" }, { "label.page_heading", "Page heading" },
            { "label.titlebar", "Titlebar style" }, { "label.sidebar_dock", "Sidebar dock" },
            { "label.sidebar_width", "Sidebar width" }, { "label.sidebar_gap", "Sidebar gap" },
            { "label.sidebar_collapsed", "Collapse sidebar" }, { "label.sidebar_icons", "Sidebar icons" },
            { "label.sidebar_labels", "Sidebar labels" }, { "label.sidebar_search", "Search field" },
            { "label.sidebar_profile", "Profile card" }, { "label.sidebar_pinned", "Pinned section" },
            { "label.sidebar_recents", "Recent pages" }, { "label.preview_width", "Preview width" },
            { "label.show_hero", "Home hero" }, { "label.show_quick_actions", "Quick actions" },
            { "label.show_dev_badges", "Development badges" },
            // ── dock names ──
            { "dock.left", "Left" }, { "dock.right", "Right" },
            { "dock.top", "Top" }, { "dock.bottom", "Bottom" },
            // ── home ──
            { "home.welcome", "WELCOME BACK" }, { "home.hello", "Hey, %s." },
            { "home.subtitle", "Everything is local. No game process is read or written." },
            { "home.quick", "Quick actions" }, { "home.pinned", "Pinned pages" },
            { "home.recent", "Recently opened" }, { "home.empty_pins", "Nothing pinned yet." },
            { "home.empty_recent", "Your history will appear here." },
            { "home.chip_version", "V7 · OBSIDIAN" }, { "home.chip_local", "LOCAL PARODY" },
            { "home.chip_pins", "%d PINS" }, { "home.open", "Open" },
            { "home.session", "Session" },
            { "home.session_hint", "CTRL+K · COMMAND PALETTE" },
            { "home.stat_profile", "PROFILE" }, { "home.stat_fps", "FPS" },
            { "home.stat_pins", "PINS" }, { "home.stat_theme", "THEME" },
            { "home.default_profile", "default" },
            // ── development status ──
            { "dev.ready", "READY" }, { "dev.beta", "BETA" },
            { "dev.work", "IN DEVELOPMENT" }, { "dev.soon", "COMING SOON" },
            { "dev.beta.title", "Beta build" }, { "dev.beta.sub", "Usable, but still being polished." },
            { "dev.work.title", "In development" }, { "dev.work.sub", "This module is being built right now." },
            { "dev.soon.title", "Coming soon" }, { "dev.soon.sub", "Planned and queued for a future build." },
            { "dev.kicker", "MODULE STATUS" }, { "dev.note", "The rest of the interface keeps working while this module is finished." },
            { "dev.back", "Back to home" }, { "dev.eta", "No date promised. It ships when it is ready." },
            // ── credits ──
            { "credits.kicker", "THANK YOU" }, { "credits.title", "Credits" },
            { "credits.subtitle", "The people, the cats and the vegetables behind Kroshik." },
            { "credits.team", "Team" }, { "credits.legal", "Legal-ish" },
            { "credits.legal_text", "Kroshik is a local interface parody. It does not read game memory, does not inject, and does not talk to any server." },
            // ── splash ──
            { "splash.skip", "CLICK OR PRESS SPACE TO SKIP" },
            { "splash.brand", "KROSHIK" }, { "splash.sub", "OBSIDIAN ATELIER" },
            // ── watermark ──
            { "wm.cfg", "CFG" }, { "wm.time", "TIME" }, { "wm.up", "UP" },
            { "wm.fps", "FPS" }, { "wm.ping", "PING" }, { "wm.srv", "SRV" },
            { "wm.steam", "STEAM" },
            { "wm.feat.rage", "RAGE" }, { "wm.feat.legit", "LEGIT" },
            { "wm.feat.esp", "ESP" }, { "wm.feat.aa", "AA" },
            // ── new shell keys ──
            { "page.select", "Select a page" }, { "page.unknown", "Unknown" },
            { "sidebar.search_tip", "Search (Ctrl+K)" },
            { "heading.compact", "Compact" }, { "heading.hero", "Hero" },
            { "heading.hidden", "Hidden" },
            { "search.placeholder", "Search pages, settings and actions..." },
            { "search.no_results", "No matches" },
            { "search.hint", "Start typing to find a page" },
            { "search.esc", "ESC  CLOSE" }, { "search.enter", "ENTER  OPEN" },
            { "search.enter_short", "ENTER" }, { "search.results", "RESULTS" },
            { "search.nav", "UP/DN  NAV" },
            { "preview.no_elements", "NO ELEMENTS ENABLED" },
            { "preview.local", "LOCAL PARODY" },
            { "preview.title", "LIVE PREVIEW" }, { "preview.demo", "DEMO" },
            { "preview.enemy", "ENEMY" }, { "preview.player", "PLAYER_01" },
            { "changelog.empty", "Changelog data not found or empty" },
            { "changelog.tag_empty", "Nothing tagged this way yet" },
            { "home.chip_pins", "%d PINS" }, { "home.open", "Open" },
            { "home.hello", "Hey, %s." },
            // ── category hints ──
            { "cat.home.hint", "Pinned pages, recents and quick actions" },
            { "cat.aimbot.hint", "Target acquisition, smoothness and shot control" },
            { "cat.visuals.hint", "ESP, chams, skeleton and world overlays" },
            { "cat.misc.hint", "Movement, camera and physics helpers" },
            { "cat.hud.hint", "Local sounds, chat and bomb helpers" },
            { "cat.ai.hint", "Offline assistant sandbox" },
            { "cat.config.hint", "Profiles, binds and interface appearance" },
            { "cat.extra.hint", "Look, roadmap and credits" },
            { "cat.default.hint", "Kroshik v7 interface" },
            // ── ready status ──
            { "dev.ready.title", "Ready" },
            { "dev.ready.sub", "This module is fully available." },
            // ── credits extras ──
            { "credits.certified", "CERTIFIED" }, { "credits.easter", "EASTER EGG" },
            { "credits.press", "PRESS" }, { "credits.secret_found", "Secret found" },
            { "credits.secret_hint", "There is a carrot hiding somewhere." },
            { "credits.role.code", "design, code, questionable ideas" },
            { "credits.role.mascot", "mascot, morale, legal advisor" },
            { "credits.role.antagonist", "antagonist" },
            { "credits.role.imgui", "IDs and emotional damage" },
            // ── sections used by the rebuilt pages ──
            { "section.main", "Main" }, { "section.accuracy", "Accuracy" },
            { "section.other", "Other" }, { "section.hitbox", "Hitbox" },
            { "section.checks", "Checks" }, { "section.master", "Master" },
            { "section.jitter", "Jitter" }, { "section.desync", "Desync" },
            { "section.fake_lag", "Fake lag" }, { "section.movement", "Movement" },
            { "section.camera", "Camera" }, { "section.speed", "Speed" },
            { "section.health", "Health" }, { "section.armor", "Armor" },
            { "section.name", "Name" }, { "section.weapon", "Weapon" },
            { "section.distance", "Distance" }, { "section.elements", "Elements" },
            { "section.style", "Style" }, { "section.fill", "Fill" },
            { "section.outline", "Outline" }, { "section.glow", "Glow" },
            { "section.skybox", "Skybox" }, { "section.fog", "Fog" },
            { "section.fullbright", "Fullbright" }, { "section.environment", "Environment" },
            { "section.spectator", "Spectator" }, { "section.state", "State" },
            { "section.kill_sound", "Kill sound" }, { "section.hitsound", "Hit sound" },
            { "section.import", "Import" }, { "section.save", "Save" },
            { "section.autosave", "Autosave" }, { "section.lang", "Language" },
            { "section.runtime", "Runtime" }, { "section.build", "Build" },
            { "section.changelog", "Changelog" }, { "section.danger", "Danger zone" },
            { "section.extra", "Extra" }, { "section.common", "Common" },
            { "section.team_colors", "Team colors" }, { "section.position", "Position" },
            { "section.presets", "Presets" }, { "section.theme", "Theme" },
            { "section.components", "Components" }, { "section.content", "Content" },
            { "section.fonts", "Fonts" }, { "section.anim", "Animation" },
            { "section.accents", "Accents" }, { "section.appearance", "Appearance" },
            // ── shell chrome ──
            { "brand.tagline", "OBSIDIAN ATELIER" },
            { "status.ready", "READY" }, { "badge.preview", "3D PREVIEW" },
            { "footer.local", "LOCAL PARODY · NO GAME DATA" },
            { "footer.palette", "CTRL+K  COMMAND PALETTE" },
            { "footer.version", "V7.0 · OBSIDIAN" },
            { "label.nickname", "NICKNAME" },
            { "unload.title", "Unload Kroshik?" },
            { "unload.sub", "The interface will close." },
            { "unload.body1", "Everything here is a local visual parody - nothing is" },
            { "unload.body2", "sent anywhere and no game process is touched." },
            { "btn.close", "Close" }, { "btn.unload", "Unload" },
            { "btn.confirm", "Confirm" }, { "btn.cancel", "Cancel" },
            { "tooltip.pin_window", "Pin window" }, { "tooltip.unpin_window", "Unpin window" },
            { "tooltip.pin_page", "Pin page" }, { "tooltip.unpin_page", "Unpin page" },
        };


        static bool LoadFile(Language lang) {
            const char* code = kCodes[lang];
            std::string path = Assets::Path(std::string("lang/") + code + ".json");

            std::ifstream f(path);
            if (!f.is_open()) {
                char buf[256];
                snprintf(buf, sizeof(buf), "[Lang] Not found: %s", path.c_str());
                Log(buf);
                return false;
            }

            try {
                json j;
                f >> j;
                for (auto& [k, v] : j.items()) {
                    if (v.is_string())
                        s_strings[lang][k] = v.get<std::string>();
                }
                char buf[256];
                snprintf(buf, sizeof(buf), "[Lang] Loaded %s (%zu strings)",
                    code, s_strings[lang].size());
                Log(buf);
                return true;
            }
            catch (const std::exception& e) {
                char buf[512];
                snprintf(buf, sizeof(buf), "[Lang] Parse error %s: %s", code, e.what());
                Log(buf);
                return false;
            }
        }

        void Init() {
            for (int i = 0; i < LANG_COUNT; ++i)
                LoadFile((Language)i);
            s_current = DetectSystemLanguage();
        }

        void SetLanguage(Language lang) {
            if (lang < 0 || lang >= LANG_COUNT) lang = LANG_EN;
            s_current = lang;
        }
        Language GetLanguage() { return s_current; }

        const char* T(const char* key) {
            if (!key) return "";
            // сначала текущий
            auto it = s_strings[s_current].find(key);
            if (it != s_strings[s_current].end()) return it->second.c_str();
            // fallback на EN
            if (s_current != LANG_EN) {
                auto it2 = s_strings[LANG_EN].find(key);
                if (it2 != s_strings[LANG_EN].end()) return it2->second.c_str();
            }
            // built-in English fallback keeps new keys readable
            auto bi = kBuiltin.find(key);
            if (bi != kBuiltin.end()) return bi->second;

            // Absolute last resort: humanise the key so the interface never
            // renders a raw "label.foo_bar". Strings are interned once.
            static std::unordered_map<std::string, std::string> s_human;
            auto h = s_human.find(key);
            if (h == s_human.end()) {
                std::string src(key);
                size_t dot = src.find_last_of('.');
                if (dot != std::string::npos) src = src.substr(dot + 1);

                // Small acronym table: without it a missing key would render
                // "Fov" / "Rcs" / "Esp", which reads like a typo.
                static const char* kAcronyms[] = {
                    "fov", "rcs", "esp", "hud", "id", "aa", "fps", "hp", "ap",
                    "ui", "ai", "wm", "ttl", "nade", "bhop", "dt", "hvh"
                };
                // Compound-segment table: this is the difference between a
                // readable "Steam ID" and a typo-looking "Wm Steamid".
                struct WordFix { const char* from; const char* to; };
                static const WordFix kWordFix[] = {
                    { "wm", "Watermark" }, { "bg", "BG" }, { "kb", "Knowledge" },
                    { "steamid", "Steam ID" }, { "thirdperson", "Third Person" },
                    { "pedalsmooth", "Pedal Smooth" }, { "bodyscale", "Body Scale" },
                    { "headscale", "Head Scale" }, { "hitchance", "Hit Chance" },
                    { "mindamage", "Min Damage" }, { "autostrafe", "Auto Strafe" },
                    { "fakelag", "Fake Lag" }, { "autowall", "Auto Wall" },
                    { "offscreen", "Off Screen" }, { "hitsound", "Hit Sound" },
                    { "doubletap", "Double Tap" }, { "fullneon", "Full Neon" },
                    { "autofire", "Auto Fire" }, { "bunnyhop", "Bunny Hop" },
                    { "edgejump", "Edge Jump" }, { "quickpeek", "Quick Peek" },
                    { "triggerbot", "Trigger Bot" }, { "antiaim", "Anti-Aim" },
                    { "aimkey", "Aim Key" }, { "nade", "Grenade" },
                    { "dist", "Distance" }, { "int", "Intensity" },
                    { "vol", "Volume" }, { "thick", "Thickness" },
                    { "traj", "Trajectory" },
                };
                auto isAcronym = [](const std::string& w) {
                    for (const char* a : kAcronyms) {
                        const char* p = a;
                        const char* q = w.c_str();
                        while (*p && *q && *p == *q) { ++p; ++q; }
                        if (*p == 0 && *q == 0) return true;
                    }
                    return false;
                };

                std::string out;
                std::string word;
                auto flush = [&]() {
                    if (word.empty()) return;
                    if (!out.empty()) out.push_back(' ');
                    const char* fix = nullptr;
                    for (const WordFix& f : kWordFix) {
                        if (word == f.from) { fix = f.to; break; }
                    }
                    if (fix) {
                        out += fix;
                    }
                    else if (isAcronym(word)) {
                        for (char c : word)
                            out.push_back((char)toupper((unsigned char)c));
                    }
                    else {
                        out.push_back((char)toupper((unsigned char)word[0]));
                        out.append(word.begin() + 1, word.end());
                    }
                    word.clear();
                };
                for (char c : src) {
                    if (c == '_' || c == '-' || c == '.' || c == ' ')
                        flush();
                    else
                        word.push_back((char)tolower((unsigned char)c));
                }
                flush();
                if (out.empty()) out = key;
                h = s_human.emplace(key, out).first;
            }
            return h->second.c_str();
        }

        const char* GetLanguageName(Language lang) {
            if (lang < 0 || lang >= LANG_COUNT) return "?";
            return kNames[lang];
        }
        const char* GetLanguageCode(Language lang) {
            if (lang < 0 || lang >= LANG_COUNT) return "en";
            return kCodes[lang];
        }

        Language DetectSystemLanguage() {
            LANGID id = GetUserDefaultUILanguage();
            int primary = id & 0xFF;
            switch (primary) {
            case 0x19: return LANG_RU;   // Russian
            case 0x22: return LANG_UK;   // Ukrainian
            case 0x1F: return LANG_TR;   // Turkish
            default:   return LANG_EN;
            }
        }

    } // namespace Lang
} // namespace Menu