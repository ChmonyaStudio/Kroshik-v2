// MenuSearch.h — Kroshik v5 · command palette
#pragma once
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuNav.h"
#include "MenuWidgets.h"
#include "MenuIcons.h"
#include "MenuLang.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <cstring>
#include <cctype>

namespace Menu {
    namespace Search {

        using namespace Style;
        using namespace W;

        struct Entry {
            const char* langKey;
            const char* categoryKey;
            const char* iconName;
            int         page;
        };

        static const Entry kEntries[] = {
            { "page.rage",     "cat.aimbot", "target",         Nav::PAGE_RAGE     },
            { "page.legit",    "cat.aimbot", "crosshair",      Nav::PAGE_LEGIT    },
            { "page.trigger",  "cat.aimbot", "zap",            Nav::PAGE_TRIGGER  },
            { "page.antiaim",  "cat.aimbot", "shield",         Nav::PAGE_ANTIAIM  },

            { "page.visuals",  "cat.common", "eye",            Nav::PAGE_VISUALS      },
            { "page.box",      "cat.common", "square",         Nav::PAGE_ESP_BOX      },
            { "page.info",     "cat.common", "info",           Nav::PAGE_ESP_INFO     },
            { "page.chams",    "cat.common", "user",           Nav::PAGE_ESP_CHAMS    },
            { "page.skeleton", "cat.common", "activity",       Nav::PAGE_ESP_SKELETON },
            { "page.status",   "cat.common", "message-square", Nav::PAGE_ESP_STATUS   },
            { "page.arrows",   "cat.common", "move",           Nav::PAGE_ESP_ARROWS   },
            { "page.colors",   "cat.common", "palette",        Nav::PAGE_ESP_COLORS   },
            { "page.world",    "cat.common", "globe",          Nav::PAGE_WORLD        },
            { "page.removals", "cat.common", "eye-off",        Nav::PAGE_REMOVALS     },

            { "page.movement", "cat.misc",   "footprints",     Nav::PAGE_MOVEMENT },
            { "page.view",     "cat.misc",   "video",          Nav::PAGE_VIEW     },
            { "page.physics",  "cat.misc",   "wind",           Nav::PAGE_PHYSICS  },

            { "page.sounds",   "cat.hud",    "volume-2",       Nav::PAGE_SOUNDS   },
            { "page.chat",     "cat.hud",    "message-square", Nav::PAGE_CHAT     },
            { "page.bomb",     "cat.hud",    "bomb",           Nav::PAGE_BOMB     },
            { "page.spec",     "cat.hud",    "eye",            Nav::PAGE_SPEC     },

            { "page.ai_chat",     "cat.ai", "message-square",     Nav::PAGE_AI_CHAT },
            { "page.ai_settings", "cat.ai", "sliders-horizontal", Nav::PAGE_AI_SETTINGS },
            { "page.ai_kb",       "cat.ai", "folder",             Nav::PAGE_AI_KNOWLEDGE },

            { "page.profiles",  "cat.config", "folder",              Nav::PAGE_PROFILES   },
            { "page.binds",     "cat.config", "keyboard",            Nav::PAGE_BINDS      },
            { "page.ui",        "cat.config", "sliders-horizontal",  Nav::PAGE_LAYOUT     },
            { "page.anim",      "cat.config", "sparkles",            Nav::PAGE_ANIMATIONS },
            { "page.language",  "cat.config", "globe",               Nav::PAGE_LANGUAGE   },
            { "page.watermark", "cat.config", "image",               Nav::PAGE_WATERMARK  },
            { "page.changelog", "cat.config", "file-text",           Nav::PAGE_CHANGELOG  },
            { "page.info",      "cat.config", "info",                Nav::PAGE_INFO       },
            { "page.debug",     "cat.config", "bug",                 Nav::PAGE_DEBUG      },
        };
        static const int kEntryCount = (int)(sizeof(kEntries) / sizeof(kEntries[0]));

        static bool  s_open = false;
        static char  s_buf[64] = "";
        static float s_anim = 0.f;
        static bool  s_focusRequested = false;
        static int   s_sel = 0;
        static float s_openedAt = -100.f;

        inline void Open() {
            s_open = true; s_buf[0] = 0; s_focusRequested = false;
            s_sel = 0; s_openedAt = Anim::g_kit.time;
        }
        inline void Close() {
            s_open = false; s_buf[0] = 0; s_focusRequested = false;
        }
        inline bool IsOpen() { return s_open; }
        inline void Toggle() { if (s_open) Close(); else Open(); }
        inline float GetAnim() { return s_anim; }

        // Advances the open/close animation. Call once per frame *before*
        // drawing the scrim and the palette so both stay in sync.
        inline void Tick() {
            s_anim = Anim::Damp(s_anim, s_open ? 1.f : 0.f, Anim::Speed(),
                Anim::g_kit.dt);
            if (!s_open && s_anim < 0.01f) s_anim = 0.f;
            if (s_open && s_anim > 0.999f) s_anim = 1.f;
        }

        inline bool StrIContains(const char* hay, const char* needle) {
            if (!hay || !needle) return false;
            if (!*needle) return true;
            size_t nlen = strlen(needle);
            for (const char* p = hay; *p; ++p) {
                size_t i = 0;
                while (i < nlen && p[i] &&
                    tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i]))
                    ++i;
                if (i == nlen) return true;
            }
            return false;
        }

        // Dim is drawn by the main window itself, because the background
        // draw list sits *behind* the menu window and would be invisible.
        inline void DrawScrim(ImDrawList* dl, ImVec2 pos, ImVec2 size) {
            if (s_anim <= 0.001f) return;
            float a = Anim::Ease::OutCubic(Anim::Clamp01(s_anim));
            dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                IM_COL32(0, 0, 0, (int)(a * 165.f)), Style::RadWin());
        }

        inline void Render(ImVec2 mainPos, ImVec2 mainSize) {
            float dt = Anim::g_kit.dt;
            (void)dt;
            if (!s_open && s_anim < 0.01f) { s_anim = 0.f; return; }

            float a = Anim::Ease::OutCubic(Anim::Clamp01(s_anim));
            if (a < 0.001f) a = 0.001f;

            float W = mainSize.x - 56.f;
            if (W < 380.f) W = mainSize.x - 24.f;
            if (W > 720.f) W = 720.f;
            if (W < 280.f) W = mainSize.x - 12.f;
            float H = mainSize.y - 64.f;
            if (H > 560.f) H = 560.f;
            if (H < 240.f) H = mainSize.y - 20.f;

            float cx = mainPos.x + (mainSize.x - W) * 0.5f;
            float cy = mainPos.y + (mainSize.y - H) * 0.5f;
            float yOff = (1.f - Anim::Ease::OutBackSoft(a)) * 22.f;
            ImVec2 wp(cx, cy + yOff);

            // The dimming scrim is created first and must never sit above the
            // palette. Focusing the palette once on open guarantees the window
            // order before the user can interact with it.
            if (s_open && !s_focusRequested)
                ImGui::SetNextWindowFocus();

            ImGui::SetNextWindowPos(wp, ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(W, H), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.f);

            ImGuiWindowFlags wf =
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                ImGuiWindowFlags_NoSavedSettings;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, RADIUS_WINDOW);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, a);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));

            if (!ImGui::Begin("##SearchOverlay", nullptr, wf)) {
                ImGui::End();
                ImGui::PopStyleColor(2);
                ImGui::PopStyleVar(4);
                return;
            }

            ImVec2 wpA = ImGui::GetWindowPos();
            ImVec2 wsA = ImGui::GetWindowSize();
            ImVec2 wMax(wpA.x + wsA.x, wpA.y + wsA.y);
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImU32 accent = Col::Accent();

            // ── card
            const float SR = Anim::Clamp(Style::g_radiusWindow, 0.f, 28.f);
            SoftShadow(dl, wpA, wMax, SR, 1.2f, 8);
            dl->AddRectFilled(wpA, wMax, Col::F4(SURFACE_CARD, 1.f), SR);
            dl->AddRectFilledMultiColor(
                ImVec2(wpA.x + SR, wpA.y),
                ImVec2(wMax.x - SR, wpA.y + wsA.y * 0.6f),
                Col::A(accent, 14), Col::A(accent, 6),
                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));
            dl->AddRect(wpA, wMax, Col::A(accent, 80), SR, 0, 1.f);
            dl->AddLine(ImVec2(wpA.x + SR, wpA.y + 1.f),
                ImVec2(wMax.x - SR, wpA.y + 1.f),
                Col::A(IM_COL32(255, 255, 255, 255), 16), 1.f);

            // ── input well
            ImVec2 inp0(wpA.x + 14.f, wpA.y + 14.f);
            ImVec2 inp1(wMax.x - 14.f, wpA.y + 56.f);
            dl->AddRectFilled(inp0, inp1, IM_COL32(255, 255, 255, 12), RADIUS_INPUT);
            dl->AddRect(inp0, inp1, Col::A(accent, 70), RADIUS_INPUT, 0, 1.f);

            Icons::IconDrawCenter("search", inp0.x + 20.f,
                (inp0.y + inp1.y) * 0.5f, 15.f, Col::A(accent, 220));

            ImGui::SetCursorScreenPos(ImVec2(inp0.x + 40.f, inp0.y + 5.f));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Text,
                ImVec4(TEXT_PRIMARY[0], TEXT_PRIMARY[1], TEXT_PRIMARY[2], 1.f));
            ImVec4 acc4 = ImGui::ColorConvertU32ToFloat4(accent);
            ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, ImVec4(
                acc4.x, acc4.y, acc4.z, 0.35f));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 9));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.f);
            ImGui::SetNextItemWidth(inp1.x - inp0.x - 78.f);

            if (s_open && !s_focusRequested) {
                ImGui::SetKeyboardFocusHere(0);
                s_focusRequested = true;
            }
            bool inputChanged = ImGui::InputTextWithHint("##search_input",
                Lang::T("search.placeholder"), s_buf, sizeof(s_buf));
            bool inputActive = ImGui::IsItemActive();
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(6);

            // close button inside the well
            {
                ImVec2 xPos(inp1.x - 32.f, inp0.y + 9.f);
                ImGui::SetCursorScreenPos(xPos);
                ImGui::PushID("search_close");
                ImGui::InvisibleButton("##sc", ImVec2(22.f, 22.f));
                bool hov = ImGui::IsItemHovered();
                if (ImGui::IsItemClicked()) Close();
                ImGui::PopID();

                ImU32 bgc = hov ? IM_COL32(240, 96, 96, 90)
                    : IM_COL32(255, 255, 255, 10);
                dl->AddRectFilled(xPos, ImVec2(xPos.x + 22.f, xPos.y + 22.f),
                    bgc, 5.f);
                Icons::IconDrawCenter("x", xPos.x + 11.f, xPos.y + 11.f, 11.f,
                    hov ? IM_COL32(255, 255, 255, 240) : Col::F4(TEXT_SECONDARY));
            }

            if (inputChanged) s_sel = 0;

            // ── filter
            int visible[128];
            int shown = 0;
            for (int i = 0; i < kEntryCount && shown < 128; ++i) {
                const auto& e = kEntries[i];
                const char* label = Lang::T(e.langKey);
                const char* cat = Lang::T(e.categoryKey);
                if (s_buf[0] && !StrIContains(label, s_buf) &&
                    !StrIContains(cat, s_buf)) continue;
                visible[shown++] = i;
            }
            if (s_sel >= shown) s_sel = shown > 0 ? shown - 1 : 0;
            if (s_sel < 0) s_sel = 0;

            auto Navigate = [&](int entryIndex) {
                const auto& e = kEntries[entryIndex];
                int cat = Nav::CategoryOfPage(e.page);
                if (cat >= 0) Nav::SetCategory(cat);
                Nav::SetPage(e.page);
                Close();
            };

            // keyboard
            if (s_open) {
                if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, true) && shown > 0)
                    s_sel = (s_sel + 1) % shown;
                if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, true) && shown > 0)
                    s_sel = (s_sel + shown - 1) % shown;
                if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) && shown > 0)
                    Navigate(visible[s_sel]);
                if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                    Close();
            }

            // ── results
            float resY = inp1.y + 10.f;
            float footH = 26.f;
            float resH = wMax.y - resY - footH - 8.f;
            if (resH > 16.f) {
                ImGui::SetCursorScreenPos(ImVec2(wpA.x + 10.f, resY));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 2));
                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
                ImGui::BeginChild("##search_results", ImVec2(W - 20.f, resH),
                    ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);

                for (int vi = 0; vi < shown; ++vi) {
                    const auto& e = kEntries[visible[vi]];
                    const char* label = Lang::T(e.langKey);
                    const char* cat = Lang::T(e.categoryKey);

                    ImGui::PushID(visible[vi]);
                    ImVec2 ip = ImGui::GetCursorScreenPos();
                    float iw = ImGui::GetContentRegionAvail().x;
                    const float IH = 38.f;

                    ImGui::InvisibleButton("##res", ImVec2(iw, IH));
                    bool rHov = ImGui::IsItemHovered();
                    bool rClk = ImGui::IsItemClicked();
                    if (rHov) s_sel = vi;

                    bool selected = (vi == s_sel);
                    ImDrawList* rdl = ImGui::GetWindowDrawList();

                    if (selected || rHov) {
                        rdl->AddRectFilled(ip, ImVec2(ip.x + iw, ip.y + IH),
                            selected ? Col::A(accent, 30) : IM_COL32(255, 255, 255, 8),
                            6.f);
                    }
                    if (selected) {
                        rdl->AddRectFilled(ip, ImVec2(ip.x + 2.f, ip.y + IH),
                            Col::A(accent, 240), 1.f);
                    }

                    // icon tile
                    ImVec2 it(ip.x + 10.f, ip.y + (IH - 22.f) * 0.5f);
                    rdl->AddRectFilled(it, ImVec2(it.x + 22.f, it.y + 22.f),
                        selected ? Col::A(accent, 40) : IM_COL32(255, 255, 255, 9),
                        5.f);
                    Icons::IconDrawCenter(e.iconName, it.x + 11.f, it.y + 11.f, 13.f,
                        selected ? Col::A(accent, 255) : Col::F4(TEXT_SECONDARY));

                    Text(selected ? F_Medium() : F_Body(), FS_Body(),
                        ImVec2(ip.x + 42.f, ip.y + (IH - FS_Body()) * 0.5f),
                        Col::F4(TEXT_PRIMARY), label);

                    ImVec2 csz = CalcText(F_Small(), FS_Small(), cat);
                    float chipW = csz.x + 14.f;
                    ImVec2 cp(ip.x + iw - chipW - 54.f, ip.y + (IH - 16.f) * 0.5f);
                    rdl->AddRectFilled(cp, ImVec2(cp.x + chipW, cp.y + 16.f),
                        IM_COL32(255, 255, 255, 7), 4.f);
                    Text(F_Medium(), FS_Small(),
                        ImVec2(cp.x + 7.f, cp.y + 3.f),
                        Col::F4(TEXT_MUTED), cat);

                    if (selected) {
                        rdl->AddRectFilled(ImVec2(ip.x + iw - 42.f, ip.y + (IH - 16.f) * 0.5f),
                            ImVec2(ip.x + iw - 10.f, ip.y + (IH + 16.f) * 0.5f),
                            Col::A(accent, 26), 4.f);
                        Text(F_Medium(), 10.f,
                            ImVec2(ip.x + iw - 36.f, ip.y + (IH - 10.f) * 0.5f),
                            Col::A(accent, 230), Lang::T("search.enter_short"));
                    }

                    if (rClk) Navigate(visible[vi]);
                    ImGui::PopID();
                }

                if (shown == 0) {
                    ImVec2 ep(wpA.x + W * 0.5f, resY + resH * 0.4f);
                    Icons::IconDrawCenter("search", ep.x, ep.y - 14.f, 22.f,
                        Col::A(IM_COL32(255, 255, 255, 255), 30));
                    const char* msg = s_buf[0] ? Lang::T("search.no_results")
                        : Lang::T("search.hint");
                    ImVec2 msz = CalcText(F_Body(), FS_Body(), msg);
                    Text(F_Body(), FS_Body(),
                        ImVec2(ep.x - msz.x * 0.5f, ep.y + 4.f),
                        Col::F4(TEXT_MUTED), msg);
                }

                ImGui::EndChild();
                ImGui::PopStyleColor();
                ImGui::PopStyleVar();
            }

            // ── footer
            {
                float fy = wMax.y - footH - 4.f;
                dl->AddLine(ImVec2(wpA.x + 12.f, fy),
                    ImVec2(wMax.x - 12.f, fy),
                    Col::A(IM_COL32(255, 255, 255, 255), 10), 1.f);

                char count[48];
                snprintf(count, sizeof(count), "%d %s", shown,
                    Lang::T("search.results"));
                Text(F_Medium(), 10.f, ImVec2(wpA.x + 15.f, fy + 8.f),
                    Col::F4(TEXT_MUTED), count);

                float rx = wMax.x - 15.f;
                TextRight(F_Medium(), 10.f, rx, fy + 8.f,
                    Col::F4(TEXT_MUTED), Lang::T("search.esc"));
                rx -= CalcText(F_Medium(), 10.f, Lang::T("search.esc")).x + 16.f;
                TextRight(F_Medium(), 10.f, rx, fy + 8.f,
                    Col::F4(TEXT_MUTED), Lang::T("search.enter"));
                rx -= CalcText(F_Medium(), 10.f, Lang::T("search.enter")).x + 16.f;
                TextRight(F_Medium(), 10.f, rx, fy + 8.f,
                    Col::F4(TEXT_MUTED), Lang::T("search.nav"));
            }

            // click outside the palette closes it
            if (s_open && !inputActive &&
                (Anim::g_kit.time - s_openedAt) > 0.15f &&
                ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
                !ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows)) {
                ImVec2 m = ImGui::GetIO().MousePos;
                if (m.x < wpA.x || m.x > wMax.x || m.y < wpA.y || m.y > wMax.y)
                    Close();
            }

            ImGui::End();
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(4);
        }

    } // namespace Search
} // namespace Menu
