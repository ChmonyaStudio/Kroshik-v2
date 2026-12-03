// MenuStyle.h — Kroshik v7 · Obsidian Atelier
// Premium design tokens for the rebuilt interface. Every surface is a
// layered graphite glass, every accent is driven by the active palette and
// every radius is intentionally generous so the shell reads as a product,
// not as a debug panel.
#pragma once
#include "imgui/imgui.h"

namespace Menu {
    namespace Style {

        // ═══════════════════════════════════════════════════════════════
        //  RADII — soft, product-grade corners
        // ═══════════════════════════════════════════════════════════════
        constexpr float RADIUS_WINDOW = 18.f;
        constexpr float RADIUS_CARD = 14.f;
        constexpr float RADIUS_BUTTON = 9.f;
        constexpr float RADIUS_INPUT = 9.f;
        constexpr float RADIUS_POPUP = 14.f;
        constexpr float RADIUS_SMALL = 7.f;
        constexpr float RADIUS_TILE = 10.f;
        constexpr float RADIUS_ROW = 9.f;
        constexpr float RADIUS_PILL = 999.f;

        // ═══════════════════════════════════════════════════════════════
        //  SPACING
        // ═══════════════════════════════════════════════════════════════
        constexpr float PAD_WINDOW = 0.f;
        constexpr float PAD_CARD = 14.f;
        constexpr float PAD_CONTENT = 16.f;
        constexpr float PAD_ROW = 6.f;
        constexpr float ROW_HEIGHT = 29.f;
        constexpr float ROW_HEIGHT_COMPACT = 23.f;
        constexpr float CARD_GAP = 12.f;
        constexpr float ROW_GAP = 3.f;
        constexpr float COLUMN_GAP = 14.f;

        // ═══════════════════════════════════════════════════════════════
        //  RUNTIME TOKENS — synced from Menu::UI every frame so the
        //  Appearance page genuinely drives the hand-drawn artwork.
        // ═══════════════════════════════════════════════════════════════
        inline float g_radiusWindow = RADIUS_WINDOW;
        inline float g_radiusCard = RADIUS_CARD;
        inline float g_radiusFrame = RADIUS_BUTTON;
        inline float g_rowHeight = ROW_HEIGHT;
        inline float g_padCard = PAD_CARD;
        inline float g_uiScale = 1.f;
        inline float g_fontScale = 1.f;
        inline float g_sidebarGap = 10.f;

        // Safe accessors: every piece of hand-drawn chrome asks these instead of
        // touching the raw tokens, so a degenerate slider value can never produce
        // a negative radius (which ImGui would silently mirror into a broken
        // silhouette) and all corners stay visually consistent.
        inline float RadWin() {
            return g_radiusWindow > 0.f ? g_radiusWindow : 0.f;
        }
        inline float RadCard() {
            return g_radiusCard > 0.f ? g_radiusCard : 0.f;
        }
        inline float RadFrame() {
            return g_radiusFrame > 0.f ? g_radiusFrame : 0.f;
        }

        constexpr float SIDEBAR_WIDTH = 214.f;
        constexpr float SIDEBAR_COLLAPSED = 68.f;
        constexpr float TITLEBAR_HEIGHT = 48.f;
        constexpr float FOOTER_HEIGHT = 30.f;
        constexpr float PREVIEW_WIDTH = 238.f;
        constexpr float PAGE_HEADING_HEIGHT = 66.f;

        constexpr float WINDOW_W_DEFAULT = 1000.f;
        constexpr float WINDOW_H_DEFAULT = 640.f;
        constexpr float WINDOW_W_MIN = 820.f;
        constexpr float WINDOW_H_MIN = 540.f;

        // ═══════════════════════════════════════════════════════════════
        //  FONTS
        // ═══════════════════════════════════════════════════════════════
        constexpr float FONT_SIZE_BODY = 13.f;
        constexpr float FONT_SIZE_SMALL = 11.f;
        constexpr float FONT_SIZE_MICRO = 10.f;
        constexpr float FONT_SIZE_HEADER = 14.f;
        constexpr float FONT_SIZE_TITLE = 18.f;
        constexpr float FONT_SIZE_HERO = 22.f;
        constexpr float FONT_SIZE_MONO = 11.f;

        // ═══════════════════════════════════════════════════════════════
        //  THEME — palettes. Carrot stays the signature default.
        // ═══════════════════════════════════════════════════════════════
        enum Theme : int {
            THEME_CARROT = 0,
            THEME_CYAN,
            THEME_PURPLE,
            THEME_MONO,
            THEME_SUNSET,
            THEME_OCEAN,
            THEME_EMERALD,
            THEME_ROSE,
            THEME_GOLD,
            THEME_COUNT
        };

        struct Palette {
            const char* name;
            float accent[4];       // core
            float accentHover[4];  // soft / hover
            float accentDim[4];    // deep / pressed
            float accentGlow[4];   // glow tint
        };

        inline const Palette& GetPalette(int theme) {
            static const Palette palettes[THEME_COUNT] = {
                // ── Carrot 🥕 — AMOLED signature ──
                { "Carrot",
                  { 1.000f, 0.478f, 0.102f, 1.f },
                  { 1.000f, 0.620f, 0.330f, 1.f },
                  { 0.870f, 0.340f, 0.000f, 1.f },
                  { 1.000f, 0.600f, 0.260f, 1.f } },
                // ── Cyan ──
                { "Cyan",
                  { 0.000f, 0.941f, 1.000f, 1.f },
                  { 0.290f, 0.960f, 1.000f, 1.f },
                  { 0.000f, 0.702f, 0.780f, 1.f },
                  { 0.180f, 0.940f, 1.000f, 1.f } },
                // ── Purple ──
                { "Purple",
                  { 0.659f, 0.333f, 0.969f, 1.f },
                  { 0.749f, 0.451f, 0.980f, 1.f },
                  { 0.502f, 0.227f, 0.780f, 1.f },
                  { 0.720f, 0.420f, 1.000f, 1.f } },
                // ── Mono ──
                { "Mono",
                  { 0.925f, 0.925f, 0.945f, 1.f },
                  { 1.000f, 1.000f, 1.000f, 1.f },
                  { 0.700f, 0.700f, 0.720f, 1.f },
                  { 0.900f, 0.900f, 0.930f, 1.f } },
                // ── Sunset ──
                { "Sunset",
                  { 1.000f, 0.290f, 0.360f, 1.f },
                  { 1.000f, 0.470f, 0.360f, 1.f },
                  { 0.820f, 0.180f, 0.300f, 1.f },
                  { 1.000f, 0.380f, 0.300f, 1.f } },
                // ── Ocean ──
                { "Ocean",
                  { 0.180f, 0.560f, 1.000f, 1.f },
                  { 0.360f, 0.700f, 1.000f, 1.f },
                  { 0.100f, 0.420f, 0.820f, 1.f },
                  { 0.300f, 0.660f, 1.000f, 1.f } },
                // ── Emerald ──
                { "Emerald",
                  { 0.180f, 0.860f, 0.540f, 1.f },
                  { 0.360f, 0.940f, 0.660f, 1.f },
                  { 0.100f, 0.660f, 0.400f, 1.f },
                  { 0.280f, 0.900f, 0.600f, 1.f } },
                // ── Rose ──
                { "Rose",
                  { 1.000f, 0.420f, 0.640f, 1.f },
                  { 1.000f, 0.600f, 0.760f, 1.f },
                  { 0.820f, 0.280f, 0.500f, 1.f },
                  { 1.000f, 0.520f, 0.700f, 1.f } },
                // ── Gold ──
                { "Gold",
                  { 0.980f, 0.760f, 0.280f, 1.f },
                  { 1.000f, 0.860f, 0.440f, 1.f },
                  { 0.820f, 0.600f, 0.160f, 1.f },
                  { 1.000f, 0.820f, 0.360f, 1.f } },
            };
            if (theme < 0 || theme >= THEME_COUNT) theme = 0;
            return palettes[theme];
        }

        inline const char* GetThemeName(int theme) {
            if (theme < 0 || theme >= THEME_COUNT) return "Carrot";
            return GetPalette(theme).name;
        }

        // ═══════════════════════════════════════════════════════════════
        //  SURFACES — obsidian graphite with a cool undertone
        // ═══════════════════════════════════════════════════════════════
        constexpr float SURFACE_BG[4] = { 0.008f, 0.008f, 0.010f, 0.998f };
        constexpr float SURFACE_PANEL[4] = { 0.022f, 0.022f, 0.026f, 0.98f };
        constexpr float SURFACE_CARD[4] = { 0.038f, 0.038f, 0.045f, 0.92f };
        constexpr float SURFACE_CARD_HOVER[4] = { 0.062f, 0.062f, 0.072f, 0.96f };
        constexpr float SURFACE_SIDEBAR[4] = { 0.014f, 0.014f, 0.018f, 0.995f };
        constexpr float SURFACE_TITLEBAR[4] = { 0.018f, 0.018f, 0.022f, 0.995f };
        constexpr float SURFACE_INPUT[4] = { 0.082f, 0.082f, 0.094f, 1.00f };
        constexpr float SURFACE_INPUT_HOVER[4] = { 0.118f, 0.118f, 0.134f, 1.00f };
        constexpr float SURFACE_TOOLTIP[4] = { 0.030f, 0.030f, 0.036f, 0.99f };
        constexpr float SURFACE_DEEP[4] = { 0.004f, 0.004f, 0.006f, 0.99f };
        constexpr float SURFACE_RAISED[4] = { 0.055f, 0.055f, 0.064f, 0.96f };
        constexpr float SURFACE_SUNKEN[4] = { 0.016f, 0.016f, 0.020f, 0.99f };
        constexpr float SURFACE_GLASS[4] = { 0.032f, 0.032f, 0.040f, 0.66f };
        constexpr float SURFACE_ROW[4] = { 0.034f, 0.034f, 0.041f, 0.78f };

        // ── Borders — hairline, luminous on hover
        constexpr float BORDER_DEFAULT[4] = { 1.f, 1.f, 1.f, 0.105f };
        constexpr float BORDER_SOFT[4] = { 1.f, 1.f, 1.f, 0.065f };
        constexpr float BORDER_HOVER[4] = { 1.f, 1.f, 1.f, 0.185f };
        constexpr float BORDER_ACTIVE[4] = { 1.f, 1.f, 1.f, 0.245f };
        constexpr float BORDER_STRONG[4] = { 1.f, 1.f, 1.f, 0.32f };

        // ═══════════════════════════════════════════════════════════════
        //  TEXT — crisp contrast ladder (brighter for AMOLED black)
        // ═══════════════════════════════════════════════════════════════
        constexpr float TEXT_PRIMARY[4] = { 0.992f, 0.994f, 1.000f, 1.f };
        constexpr float TEXT_SECONDARY[4] = { 0.845f, 0.855f, 0.890f, 1.f };
        constexpr float TEXT_MUTED[4] = { 0.675f, 0.690f, 0.735f, 1.f };
        constexpr float TEXT_DISABLED[4] = { 0.465f, 0.478f, 0.520f, 1.f };
        constexpr float TEXT_FAINT[4] = { 0.350f, 0.362f, 0.400f, 1.f };

        // ═══════════════════════════════════════════════════════════════
        //  SEMANTIC
        // ═══════════════════════════════════════════════════════════════
        constexpr float COLOR_SUCCESS[4] = { 0.243f, 0.851f, 0.529f, 1.f };
        constexpr float COLOR_DANGER[4] = { 0.949f, 0.353f, 0.353f, 1.f };
        constexpr float COLOR_WARNING[4] = { 1.000f, 0.749f, 0.290f, 1.f };
        constexpr float COLOR_INFO[4] = { 0.400f, 0.694f, 1.000f, 1.f };
        constexpr float COLOR_VIOLET[4] = { 0.659f, 0.333f, 0.969f, 1.f };

        // ═══════════════════════════════════════════════════════════════
        //  HELPERS
        // ═══════════════════════════════════════════════════════════════
        inline ImU32 U32(const float c[4]) {
            return ImGui::ColorConvertFloat4ToU32(ImVec4(c[0], c[1], c[2], c[3]));
        }
        inline ImU32 U32A(const float c[4], float aMul) {
            return ImGui::ColorConvertFloat4ToU32(ImVec4(c[0], c[1], c[2], c[3] * aMul));
        }
        inline ImU32 U32V(const ImVec4& c) {
            return ImGui::ColorConvertFloat4ToU32(c);
        }
        inline ImVec4 V4(const float c[4]) { return ImVec4(c[0], c[1], c[2], c[3]); }
        inline ImVec4 V4A(const float c[4], float aMul) {
            return ImVec4(c[0], c[1], c[2], c[3] * aMul);
        }
        inline ImVec4 V4V(const ImVec4& c) { return c; }

    } // namespace Style
} // namespace Menu
