// MenuIcons.cpp — Kroshik v5 · fonts (Cyrillic) + SVG icon cache
#include "MenuIcons.h"
#include "MenuStyle.h"
#include "Assets.h"
#include "TextureLoader.h"
#include "SvgLoader.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <Windows.h>
#include <cstdio>
#include <string>
#include <unordered_map>

extern void Log(const char* text);

namespace Menu {
    namespace Icons {

        using namespace Style;

        // ═══════════════════════════════════════════════════════════════
        //  FONTS
        // ═══════════════════════════════════════════════════════════════
        static ImFont* s_body = nullptr;
        static ImFont* s_medium = nullptr;
        static ImFont* s_semi = nullptr;
        static ImFont* s_small = nullptr;
        static ImFont* s_header = nullptr;
        static ImFont* s_title = nullptr;
        static bool    s_fontsLoaded = false;

        // ═══════════════════════════════════════════════════════════════
        //  SVG ICON CACHE
        // ═══════════════════════════════════════════════════════════════
        static std::unordered_map<std::string, ImTextureID> s_icons;
        static bool s_iconsLoaded = false;

        // Raster size for the SVGs. 96 px keeps the 27 px titlebar buttons
        // crisp on 125–150 % DPI scaling.
        static const int ICON_RASTER_SIZE = 96;

        // Every icon the menu references. Keep this list in sync with the
        // files under assets/icons/<name>.svg.
        static const char* kIconNames[] = {
            // navigation / categories
            "crosshair", "target", "eye", "eye-off",
            "settings-2", "sliders-horizontal", "file-text",
            "keyboard", "globe", "palette", "info", "bug",
            "sparkles", "search", "power", "x",
            "chevron-down", "chevron-right", "chevron-up", "chevron-left",
            "user", "folder", "message-square",
            // features
            "shield", "shield-check", "heart", "activity",
            "move", "footprints", "wind", "zap", "flame",
            "sun", "moon", "cloud", "cloud-rain",
            "bomb", "skull", "ruler", "scale",
            "volume-2", "music", "image", "camera", "video", "wifi",
            "mouse-pointer", "gamepad-2", "headphones",
            "box", "square", "circle", "check",
            "plus", "minus", "trash",
            "save", "download", "upload", "refresh-cw",
            "copy", "clipboard", "external-link",
            "crown", "award", "star",
            "triangle-alert", "circle-alert", "circle-check", "circle-x",
            "brain", "message-circle", "bot", "book-open",
            // v7 additions
            "home", "layout", "terminal", "hammer", "rocket",
            "pin", "pin-off", "bell", "coffee", "cat",
            "party-popper", "wand", "type", "panel-left", "grip",
            "circle-dot", "clock", "construction", "hourglass",
            "chevrons-up-down", "check-check", "maximize-2", "minimize-2",
            "lock", "unlock", "paintbrush", "monitor", "list",
            "grid", "columns", "rows", "refresh-ccw", "rotate-ccw",
            "log-out", "settings", "menu", "more-horizontal",
            "zap-off", "scan-eye", "layers", "box-select", "focus",
        };

        // ─────────────────────────────────────────────────────────────
        //  helpers
        // ─────────────────────────────────────────────────────────────
        static bool FileExists(const std::string& path) {
            DWORD a = GetFileAttributesA(path.c_str());
            return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
        }

        static ImFontConfig MakeConfig(ImGuiIO& io, bool merge = false) {
            ImFontConfig cfg;
            // More samples keep the 10–11 px subtitle faces crisp on AMOLED
            // black instead of soft/blurry. Horizontal advances stay snapped
            // to whole pixels so labels do not shimmer while the shell moves;
            // vertical oversampling is safe because the UI is pixel-aligned.
            cfg.OversampleH = 3;
            cfg.OversampleV = 2;
            cfg.PixelSnapH = true;
            cfg.MergeMode = merge;
            // Latin + Cyrillic + punctuation: the UI is bilingual.
            cfg.GlyphRanges = io.Fonts->GetGlyphRangesCyrillic();
            return cfg;
        }

        static ImFont* LoadFile(ImGuiIO& io, const std::string& path, float size,
            bool merge = false)
        {
            if (!FileExists(path)) {
                char buf[256];
                snprintf(buf, sizeof(buf), "[Icons] missing font: %s", path.c_str());
                Log(buf);
                return nullptr;
            }
            ImFontConfig cfg = MakeConfig(io, merge);
            ImFont* f = io.Fonts->AddFontFromFileTTF(path.c_str(), size, &cfg);
            if (!f) {
                char buf[256];
                snprintf(buf, sizeof(buf), "[Icons] failed to load %s", path.c_str());
                Log(buf);
            }
            return f;
        }

        static ImFont* LoadKroshik(ImGuiIO& io, float size) {
            return LoadFile(io, Assets::Path("fonts/kroshikv2.ttf"), size, false);
        }

        static ImFont* LoadInter(ImGuiIO& io, const char* file, float size) {
            return LoadFile(io, Assets::Path(std::string("fonts/") + file),
                size, false);
        }

        static ImFont* LoadSegoe(ImGuiIO& io, float size, bool merge = false) {
            return LoadFile(io, "C:\\Windows\\Fonts\\segoeui.ttf", size, merge);
        }

        // One UI face with a deterministic fallback chain:
        //   kroshikv2 → Inter → Segoe UI → built-in ImGui font
        static ImFont* LoadFace(ImGuiIO& io, const char* interFile, float size) {
            bool primary = true;
            ImFont* f = LoadKroshik(io, size);
            if (!f) f = LoadInter(io, interFile, size);
            if (!f) {
                f = LoadSegoe(io, size, false);
                primary = false;
            }
            if (!f) {
                f = io.Fonts->AddFontDefault();
                primary = false;
            }
            // MergeMode appends only glyphs that are missing from the face;
            // this guarantees Cyrillic labels even with Latin-only fonts.
            if (f && primary) LoadSegoe(io, size, true);
            return f;
        }

        void LoadFonts(ImGuiIO& io) {
            if (s_fontsLoaded) return;
            s_fontsLoaded = true;

            // Primary faces. Kroshik is used at several sizes so the
            // typographic ladder stays consistent.
            s_body = LoadFace(io, "Inter-Regular.ttf", FONT_SIZE_BODY);
            s_medium = LoadFace(io, "Inter-Medium.ttf", FONT_SIZE_BODY);
            s_semi = LoadFace(io, "Inter-SemiBold.ttf", FONT_SIZE_BODY);
            s_small = LoadFace(io, "Inter-Regular.ttf", FONT_SIZE_SMALL);
            s_header = LoadFace(io, "Inter-SemiBold.ttf", FONT_SIZE_HEADER);
            s_title = LoadFace(io, "Inter-SemiBold.ttf", FONT_SIZE_TITLE);

            if (!s_medium) s_medium = s_body;
            if (!s_semi)   s_semi = s_body;
            if (!s_small)  s_small = s_body;
            if (!s_header) s_header = s_body;
            if (!s_title)  s_title = s_body;

            io.FontDefault = s_body;
            Log("[Icons] Fonts loaded (v5, Cyrillic ranges)");
        }

        // ═══════════════════════════════════════════════════════════════
        //  SVG ICON LOADER
        // ═══════════════════════════════════════════════════════════════
        void LoadIcons() {
            if (s_iconsLoaded) return;
            s_iconsLoaded = true;

            int total = (int)(sizeof(kIconNames) / sizeof(kIconNames[0]));
            int loaded = 0;

            for (int i = 0; i < total; ++i) {
                const char* name = kIconNames[i];
                if (!name || s_icons.find(name) != s_icons.end()) continue;

                std::string path = Assets::Path(
                    std::string("icons/") + name + ".svg");

                ImTextureID tex = SvgLoader::LoadSvg(
                    path.c_str(), ICON_RASTER_SIZE, ICON_RASTER_SIZE);

                if (tex) {
                    s_icons[name] = tex;
                    loaded++;
                }
            }

            char buf[128];
            snprintf(buf, sizeof(buf), "[Icons] Loaded %d/%d SVG icons",
                loaded, total);
            Log(buf);
        }

        // ═══════════════════════════════════════════════════════════════
        //  GETTERS
        // ═══════════════════════════════════════════════════════════════
        ImFont* Body() { return s_body; }
        ImFont* Medium() { return s_medium; }
        ImFont* SemiBold() { return s_semi; }
        ImFont* Small() { return s_small; }
        ImFont* Header() { return s_header; }
        ImFont* Title() { return s_title; }

        ImTextureID Icon(const char* name) {
            if (!name) return 0;
            auto it = s_icons.find(name);
            if (it == s_icons.end()) return 0;
            return it->second;
        }

        // ═══════════════════════════════════════════════════════════════
        //  ICON DRAW
        // ═══════════════════════════════════════════════════════════════
        void IconDraw(const char* name, float x, float y, float size,
            ImU32 tint)
        {
            ImTextureID tex = Icon(name);
            if (!tex) return;

            ImGui::GetWindowDrawList()->AddImage(
                tex, ImVec2(x, y), ImVec2(x + size, y + size),
                ImVec2(0, 0), ImVec2(1, 1), tint);
        }

        void IconDrawCenter(const char* name, float cx, float cy, float size,
            ImU32 tint)
        {
            IconDraw(name, cx - size * 0.5f, cy - size * 0.5f, size, tint);
        }

        bool IsLoaded() { return s_fontsLoaded && s_iconsLoaded; }

    } // namespace Icons
} // namespace Menu
