// MenuNav.cpp — Kroshik v7
#include "MenuNav.h"
#include "MenuAnim.h"
#include "Menu.h"
#include <cstdint>

namespace Menu {
    namespace Nav {

        static int   s_category = CAT_HOME;
        static int   s_page = PAGE_HOME;
        static float s_pageAnim = 1.f;
        static int   s_transitionDir = 1;
        static bool  s_scrollReset = false;

        void Init() {
            s_category = CAT_HOME;
            s_page = PAGE_HOME;
            s_pageAnim = 1.f;
            s_transitionDir = 1;
            s_scrollReset = false;

            // A fresh install starts with a few useful pins.
            if (UI::pinnedCount == 0) {
                PinPage(PAGE_HOME);
                PinPage(PAGE_RAGE);
                PinPage(PAGE_VISUALS);
            }
        }

        int  GetCategory() { return s_category; }
        void SetCategory(int cat) {
            if (cat < 0 || cat >= CAT_COUNT) cat = CAT_HOME;
            s_category = cat;
        }
        int  GetPage() { return s_page; }
        void SetPage(int page) {
            if (page == s_page) return;
            s_transitionDir = (page > s_page) ? 1 : -1;
            s_page = page;
            s_pageAnim = 0.f;
            s_scrollReset = true;
            PushRecent(page);
            int cat = CategoryOfPage(page);
            if (cat >= 0) s_category = cat;
        }

        float GetPageAnim() { return s_pageAnim; }
        void  ResetPageAnim() { s_pageAnim = 0.f; }
        void  TickPageAnim(float dt) {
            if (s_pageAnim >= 1.f) { s_pageAnim = 1.f; return; }
            float sp = Menu::Anim::Speed();
            if (sp <= 0.f) { s_pageAnim = 1.f; return; }
            s_pageAnim += dt * sp / 12.f;
            if (s_pageAnim > 1.f) s_pageAnim = 1.f;
        }

        int  GetTransitionDir() { return s_transitionDir; }
        bool ConsumeScrollReset() {
            bool v = s_scrollReset;
            s_scrollReset = false;
            return v;
        }

        int CategoryOfPage(int page) {
            switch (page) {
            case PAGE_HOME:
                return CAT_HOME;

            case PAGE_RAGE: case PAGE_LEGIT:
            case PAGE_TRIGGER: case PAGE_ANTIAIM:
                return CAT_AIMBOT;

            case PAGE_AI_CHAT:
            case PAGE_AI_SETTINGS:
            case PAGE_AI_KNOWLEDGE:
                return CAT_AI;

            case PAGE_VISUALS: case PAGE_ESP_BOX: case PAGE_ESP_INFO:
            case PAGE_ESP_CHAMS: case PAGE_ESP_SKELETON: case PAGE_ESP_STATUS:
            case PAGE_ESP_ARROWS: case PAGE_ESP_COLORS:
            case PAGE_ESP_LAYOUT:
            case PAGE_WORLD: case PAGE_REMOVALS:
                return CAT_VISUALS;

            case PAGE_MOVEMENT: case PAGE_VIEW: case PAGE_PHYSICS:
                return CAT_MISC;

            case PAGE_HUD: case PAGE_SOUNDS: case PAGE_CHAT:
            case PAGE_BOMB: case PAGE_SPEC:
                return CAT_HUD;

            case PAGE_PROFILES: case PAGE_BINDS: case PAGE_LAYOUT:
            case PAGE_ANIMATIONS: case PAGE_LANGUAGE: case PAGE_WATERMARK:
            case PAGE_CHANGELOG: case PAGE_SCRIPTS:
            case PAGE_INFO: case PAGE_DEBUG:
                return CAT_CONFIG;

            case PAGE_APPEARANCE: case PAGE_CREDITS:
                return CAT_EXTRA;

            default:
                return -1;
            }
        }

        bool PageHasPreview(int page) {
            return page == PAGE_VISUALS || page == PAGE_ESP_COLORS ||
                page == PAGE_ESP_BOX || page == PAGE_ESP_INFO ||
                page == PAGE_ESP_CHAMS || page == PAGE_ESP_SKELETON ||
                page == PAGE_AI_CHAT || page == PAGE_HOME;
        }

        // ═══════════════════════════════════════════════════════════
        //  PINS
        // ═══════════════════════════════════════════════════════════
        bool IsPinned(int page) {
            if (page < 0 || page >= 1024) return false;
            return UI::pinnedPages[page];
        }

        void PinPage(int page) {
            if (page < 0 || page >= 1024 || UI::pinnedPages[page]) return;
            UI::pinnedPages[page] = true;
            if (UI::pinnedCount < 64)
                UI::pinnedOrder[UI::pinnedCount++] = page;
        }

        void UnpinPage(int page) {
            if (page < 0 || page >= 1024) return;
            UI::pinnedPages[page] = false;
            for (int i = 0; i < UI::pinnedCount; ++i) {
                if (UI::pinnedOrder[i] == page) {
                    for (int j = i; j + 1 < UI::pinnedCount; ++j)
                        UI::pinnedOrder[j] = UI::pinnedOrder[j + 1];
                    --UI::pinnedCount;
                    if (UI::pinnedCount < 0) UI::pinnedCount = 0;
                    break;
                }
            }
        }

        void TogglePin(int page) {
            if (IsPinned(page)) UnpinPage(page);
            else PinPage(page);
        }

        int PinnedCount() { return UI::pinnedCount; }
        int PinnedAt(int index) {
            if (index < 0 || index >= UI::pinnedCount) return PAGE_NONE;
            return UI::pinnedOrder[index];
        }

        void MovePinned(int index, int delta) {
            int to = index + delta;
            if (index < 0 || index >= UI::pinnedCount) return;
            if (to < 0 || to >= UI::pinnedCount) return;
            int tmp = UI::pinnedOrder[index];
            UI::pinnedOrder[index] = UI::pinnedOrder[to];
            UI::pinnedOrder[to] = tmp;
        }

        void ClearPins() {
            for (int i = 0; i < 1024; ++i) UI::pinnedPages[i] = false;
            UI::pinnedCount = 0;
        }

        // ═══════════════════════════════════════════════════════════
        //  RECENTS
        // ═══════════════════════════════════════════════════════════
        void PushRecent(int page) {
            if (page == PAGE_NONE) return;
            int found = -1;
            for (int i = 0; i < UI::recentCount; ++i)
                if (UI::recentPages[i] == page) { found = i; break; }

            if (found >= 0) {
                for (int i = found; i + 1 < UI::recentCount; ++i)
                    UI::recentPages[i] = UI::recentPages[i + 1];
                --UI::recentCount;
            }
            for (int i = UI::recentCount; i > 0; --i)
                UI::recentPages[i] = UI::recentPages[i - 1];
            UI::recentPages[0] = page;
            if (UI::recentCount < 8) ++UI::recentCount;
        }

        int RecentCount() { return UI::recentCount; }
        int RecentAt(int index) {
            if (index < 0 || index >= UI::recentCount) return PAGE_NONE;
            return UI::recentPages[index];
        }

    } // namespace Nav
} // namespace Menu
