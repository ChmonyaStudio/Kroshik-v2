// MenuNav.h — Kroshik v7 · navigation, pins and page metadata
#pragma once
#include "imgui/imgui.h"
#include "MenuLang.h"

namespace Menu {
    namespace Nav {

        enum Category : int {
            CAT_AIMBOT = 0,
            CAT_VISUALS,
            CAT_MISC,
            CAT_HUD,
            CAT_AI,
            CAT_CONFIG,
            CAT_HOME,
            CAT_EXTRA,
            CAT_COUNT
        };

        enum Page : int {
            PAGE_NONE = -1,

            // ─── AIMBOT ───
            PAGE_RAGE = 0, PAGE_LEGIT, PAGE_TRIGGER, PAGE_ANTIAIM,

            // ─── VISUALS ───
            PAGE_VISUALS = 100, PAGE_ESP_BOX, PAGE_ESP_INFO, PAGE_ESP_CHAMS,
            PAGE_ESP_SKELETON, PAGE_ESP_STATUS, PAGE_ESP_ARROWS,
            PAGE_ESP_COLORS, PAGE_WORLD, PAGE_REMOVALS, PAGE_ESP_LAYOUT,

            // ─── MISC (движение, камера, оружие) ───
            PAGE_MOVEMENT = 200, PAGE_VIEW, PAGE_PHYSICS,

            // ─── HUD (звуки, чат, bomb, spec) ───
            PAGE_HUD = 250, PAGE_SOUNDS, PAGE_CHAT, PAGE_BOMB, PAGE_SPEC,

            // ─── CONFIG ───
            PAGE_PROFILES = 300, PAGE_BINDS, PAGE_LAYOUT,
            PAGE_ANIMATIONS, PAGE_LANGUAGE, PAGE_WATERMARK,
            PAGE_CHANGELOG, PAGE_SCRIPTS,

            // ─── AI ───
            PAGE_AI_CHAT = 350, PAGE_AI_SETTINGS, PAGE_AI_KNOWLEDGE,

            // ─── INFO ───
            PAGE_INFO = 400, PAGE_DEBUG,

            // ─── HOME / EXTRA ───
            PAGE_HOME = 500,
            PAGE_APPEARANCE = 510, PAGE_CREDITS = 514,
        };

        // Sidebar order. Home is intentionally first.
        inline const int kCategoryOrder[] = {
            CAT_HOME, CAT_AIMBOT, CAT_VISUALS, CAT_MISC,
            CAT_HUD, CAT_AI, CAT_CONFIG, CAT_EXTRA
        };
        inline constexpr int kCategoryOrderCount =
            (int)(sizeof(kCategoryOrder) / sizeof(kCategoryOrder[0]));

        void Init();

        int  GetCategory();
        void SetCategory(int cat);
        int  GetPage();
        void SetPage(int page);

        float GetPageAnim();
        void  ResetPageAnim();
        void  TickPageAnim(float dt);

        int   GetTransitionDir();
        bool  ConsumeScrollReset();

        int  CategoryOfPage(int page);
        bool PageHasPreview(int page);

        // ─── Pins ───
        bool IsPinned(int page);
        void TogglePin(int page);
        void PinPage(int page);
        void UnpinPage(int page);
        int  PinnedCount();
        int  PinnedAt(int index);
        void MovePinned(int index, int delta);
        void ClearPins();

        // ─── Recents ───
        void PushRecent(int page);
        int  RecentCount();
        int  RecentAt(int index);

        // ─── Metadata ───
        inline const char* PageLabel(int page) {
            switch (page) {
            case PAGE_HOME:         return Lang::T("page.home");
            case PAGE_RAGE:         return Lang::T("page.rage");
            case PAGE_LEGIT:        return Lang::T("page.legit");
            case PAGE_TRIGGER:      return Lang::T("page.trigger");
            case PAGE_ANTIAIM:      return Lang::T("page.antiaim");
            case PAGE_VISUALS:      return Lang::T("page.visuals");
            case PAGE_ESP_BOX:      return Lang::T("page.box");
            case PAGE_ESP_INFO:     return Lang::T("page.info");
            case PAGE_ESP_CHAMS:    return Lang::T("page.chams");
            case PAGE_ESP_SKELETON: return Lang::T("page.skeleton");
            case PAGE_ESP_STATUS:   return Lang::T("page.status");
            case PAGE_ESP_ARROWS:   return Lang::T("page.arrows");
            case PAGE_ESP_COLORS:   return Lang::T("page.colors");
            case PAGE_ESP_LAYOUT:   return Lang::T("page.esp_layout");
            case PAGE_WORLD:        return Lang::T("page.world");
            case PAGE_REMOVALS:     return Lang::T("page.removals");
            case PAGE_MOVEMENT:     return Lang::T("page.movement");
            case PAGE_VIEW:         return Lang::T("page.view");
            case PAGE_PHYSICS:      return Lang::T("page.physics");
            case PAGE_HUD:          return Lang::T("page.hud");
            case PAGE_SOUNDS:       return Lang::T("page.sounds");
            case PAGE_CHAT:         return Lang::T("page.chat");
            case PAGE_BOMB:         return Lang::T("page.bomb");
            case PAGE_SPEC:         return Lang::T("page.spec");
            case PAGE_PROFILES:     return Lang::T("page.profiles");
            case PAGE_BINDS:        return Lang::T("page.binds");
            case PAGE_LAYOUT:       return Lang::T("page.ui");
            case PAGE_ANIMATIONS:   return Lang::T("page.anim");
            case PAGE_LANGUAGE:     return Lang::T("page.language");
            case PAGE_WATERMARK:    return Lang::T("page.watermark");
            case PAGE_CHANGELOG:    return Lang::T("page.changelog");
            case PAGE_SCRIPTS:      return Lang::T("page.scripts");
            case PAGE_AI_CHAT:      return Lang::T("page.ai_chat");
            case PAGE_AI_SETTINGS:  return Lang::T("page.ai_settings");
            case PAGE_AI_KNOWLEDGE: return Lang::T("page.ai_kb");
            case PAGE_INFO:         return Lang::T("page.info_page");
            case PAGE_DEBUG:        return Lang::T("page.debug");
            case PAGE_APPEARANCE:   return Lang::T("page.appearance");
            case PAGE_CREDITS:      return Lang::T("page.credits");
            default:                return Lang::T("page.unknown");
            }
        }

        inline const char* CategoryLabel(int cat) {
            switch (cat) {
            case CAT_HOME:    return Lang::T("page.home");
            case CAT_AIMBOT:  return Lang::T("cat.aimbot");
            case CAT_VISUALS: return Lang::T("cat.common");
            case CAT_MISC:    return Lang::T("cat.misc");
            case CAT_HUD:     return Lang::T("cat.hud");
            case CAT_AI:      return Lang::T("cat.ai");
            case CAT_CONFIG:  return Lang::T("cat.config");
            case CAT_EXTRA:   return Lang::T("cat.extra");
            default:          return "";
            }
        }

        inline const char* PageIcon(int page) {
            switch (page) {
            case PAGE_HOME:         return "sparkles";
            case PAGE_RAGE:         return "target";
            case PAGE_LEGIT:        return "crosshair";
            case PAGE_TRIGGER:      return "zap";
            case PAGE_ANTIAIM:      return "shield";
            case PAGE_VISUALS:      return "eye";
            case PAGE_ESP_BOX:      return "square";
            case PAGE_ESP_INFO:     return "info";
            case PAGE_ESP_CHAMS:    return "user";
            case PAGE_ESP_SKELETON: return "activity";
            case PAGE_ESP_STATUS:   return "message-square";
            case PAGE_ESP_ARROWS:   return "move";
            case PAGE_ESP_COLORS:   return "palette";
            case PAGE_ESP_LAYOUT:   return "layout";
            case PAGE_WORLD:        return "globe";
            case PAGE_REMOVALS:     return "eye-off";
            case PAGE_MOVEMENT:     return "footprints";
            case PAGE_VIEW:         return "video";
            case PAGE_PHYSICS:      return "wind";
            case PAGE_SOUNDS:       return "volume-2";
            case PAGE_CHAT:         return "message-square";
            case PAGE_BOMB:         return "bomb";
            case PAGE_SPEC:         return "eye";
            case PAGE_AI_CHAT:      return "message-square";
            case PAGE_AI_SETTINGS:  return "sliders-horizontal";
            case PAGE_AI_KNOWLEDGE: return "folder";
            case PAGE_PROFILES:     return "folder";
            case PAGE_BINDS:        return "keyboard";
            case PAGE_LAYOUT:       return "sliders-horizontal";
            case PAGE_ANIMATIONS:   return "sparkles";
            case PAGE_LANGUAGE:     return "globe";
            case PAGE_WATERMARK:    return "image";
            case PAGE_CHANGELOG:    return "file-text";
            case PAGE_SCRIPTS:      return "terminal";
            case PAGE_INFO:         return "info";
            case PAGE_DEBUG:        return "bug";
            case PAGE_APPEARANCE:   return "palette";
            case PAGE_CREDITS:      return "crown";
            default:                return "circle";
            }
        }

        inline const char* PageSubtitle(int page) {
            switch (page) {
            case PAGE_HOME:         return "Your command deck, pinned pages and live status";
            case PAGE_RAGE:         return "Target acquisition, accuracy and shot control";
            case PAGE_LEGIT:        return "Human-like aiming with fine-grained smoothing";
            case PAGE_TRIGGER:      return "Automatic fire under precise conditions";
            case PAGE_ANTIAIM:      return "Pitch, yaw, desync and animation breaking";
            case PAGE_VISUALS:      return "ESP master switches and element overview";
            case PAGE_ESP_BOX:      return "Box styles, fills, glow and outlines";
            case PAGE_ESP_INFO:     return "Health, armor, names, weapons and distance";
            case PAGE_ESP_CHAMS:    return "Material overlays for models and weapons";
            case PAGE_ESP_SKELETON: return "Bone rendering and glow";
            case PAGE_ESP_STATUS:   return "State icons for scoped, defusing, bomb and more";
            case PAGE_ESP_ARROWS:   return "Off-screen direction indicators";
            case PAGE_ESP_COLORS:   return "One place for every visual color";
            case PAGE_ESP_LAYOUT:   return "Anchor, slot, offsets and font size per element";
            case PAGE_WORLD:        return "Skybox, fog, fullbright and weather";
            case PAGE_REMOVALS:     return "Remove visual noise and weapon kick";
            case PAGE_MOVEMENT:     return "Bunnyhop, strafe, edge jump and auto-peek";
            case PAGE_VIEW:         return "Camera distance, height and field of view";
            case PAGE_PHYSICS:      return "Recoil, spread and weapon handling";
            case PAGE_SOUNDS:       return "Hit sounds, kill sounds and volumes";
            case PAGE_CHAT:         return "Chat spammer, auto-ez and nickname tools";
            case PAGE_BOMB:         return "Bomb HUD and last-tick defuse";
            case PAGE_SPEC:         return "Spectator list appearance and behavior";
            case PAGE_AI_CHAT:      return "Offline assistant sandbox";
            case PAGE_AI_SETTINGS:  return "Assistant preferences";
            case PAGE_AI_KNOWLEDGE: return "Local knowledge base";
            case PAGE_PROFILES:     return "Save, import and autosave configurations";
            case PAGE_BINDS:        return "Every keybind in one place";
            case PAGE_LAYOUT:       return "Components, density and typography";
            case PAGE_ANIMATIONS:   return "Global motion presets and speed";
            case PAGE_LANGUAGE:     return "Interface language";
            case PAGE_WATERMARK:    return "On-screen watermark content and position";
            case PAGE_CHANGELOG:    return "Release notes and history";
            case PAGE_SCRIPTS:      return "Local script loading and reload behavior";
            case PAGE_INFO:         return "Build details, assets and credits";
            case PAGE_DEBUG:        return "Runtime diagnostics and UI state";
            case PAGE_APPEARANCE:   return "Accent, glass, aurora, grain and geometry";
            case PAGE_CREDITS:      return "The people and carrots behind Kroshik";
            default:                return "Kroshik v7 interface";
            }
        }

        inline const char* CategoryIcon(int cat) {
            switch (cat) {
            case CAT_HOME:    return "sparkles";
            case CAT_AIMBOT:  return "crosshair";
            case CAT_VISUALS: return "eye";
            case CAT_MISC:    return "settings-2";
            case CAT_HUD:     return "message-square";
            case CAT_AI:      return "brain";
            case CAT_CONFIG:  return "sliders-horizontal";
            case CAT_EXTRA:   return "rocket";
            default:          return "circle";
            }
        }

    } // namespace Nav
} // namespace Menu
