// MenuSidebar.h — Kroshik v7 · detached, dockable navigation rail
// The rail is a real ImGui window of its own. It appears with the menu,
// follows the shell on the docked edge and can be dragged to any of the four
// sides; on release it snaps to the nearest side.
#pragma once
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuNav.h"
#include "MenuWidgets.h"
#include "MenuIcons.h"
#include "MenuLang.h"
#include "MenuSearch.h"
#include "MenuWip.h"
#include "Menu.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <cstring>
#include <cstdio>
#include <cmath>

namespace Menu {
    namespace Sidebar {

        using namespace Style;
        using namespace W;

        // ═══════════════════════════════════════════════════════════════
        //  DATA — labels come from Nav::PageLabel / Nav::CategoryLabel
        // ═══════════════════════════════════════════════════════════════
        struct PageDef {
            int         pageId;
            const char* iconName;
        };

        struct CategoryDef {
            int         cat;
            int         count;
            PageDef     pages[12];
        };

        static const CategoryDef kCategories[Nav::CAT_COUNT] = {
            // CAT_AIMBOT
            { Nav::CAT_AIMBOT, 4, {
                { Nav::PAGE_RAGE,     "target" },
                { Nav::PAGE_LEGIT,    "crosshair" },
                { Nav::PAGE_TRIGGER,  "zap" },
                { Nav::PAGE_ANTIAIM,  "shield" },
            } },
            // CAT_VISUALS
            { Nav::CAT_VISUALS, 11, {
                { Nav::PAGE_VISUALS,      "eye" },
                { Nav::PAGE_ESP_BOX,      "square" },
                { Nav::PAGE_ESP_INFO,     "info" },
                { Nav::PAGE_ESP_CHAMS,    "user" },
                { Nav::PAGE_ESP_SKELETON, "activity" },
                { Nav::PAGE_ESP_STATUS,   "message-square" },
                { Nav::PAGE_ESP_ARROWS,   "move" },
                { Nav::PAGE_ESP_COLORS,   "palette" },
                { Nav::PAGE_ESP_LAYOUT,   "layout" },
                { Nav::PAGE_WORLD,        "globe" },
                { Nav::PAGE_REMOVALS,     "eye-off" },
            } },
            // CAT_MISC
            { Nav::CAT_MISC, 3, {
                { Nav::PAGE_MOVEMENT, "footprints" },
                { Nav::PAGE_VIEW,     "video" },
                { Nav::PAGE_PHYSICS,  "wind" },
            } },
            // CAT_HUD
            { Nav::CAT_HUD, 4, {
                { Nav::PAGE_SOUNDS, "volume-2" },
                { Nav::PAGE_CHAT,   "message-square" },
                { Nav::PAGE_BOMB,   "bomb" },
                { Nav::PAGE_SPEC,   "eye" },
            } },
            // CAT_AI
            { Nav::CAT_AI, 3, {
                { Nav::PAGE_AI_CHAT,      "message-square" },
                { Nav::PAGE_AI_SETTINGS,  "sliders-horizontal" },
                { Nav::PAGE_AI_KNOWLEDGE, "folder" },
            } },
            // CAT_CONFIG
            { Nav::CAT_CONFIG, 8, {
                { Nav::PAGE_PROFILES,   "folder" },
                { Nav::PAGE_BINDS,      "keyboard" },
                { Nav::PAGE_LAYOUT,     "layout" },
                { Nav::PAGE_ANIMATIONS, "sparkles" },
                { Nav::PAGE_LANGUAGE,   "globe" },
                { Nav::PAGE_WATERMARK,  "image" },
                { Nav::PAGE_CHANGELOG,  "file-text" },
                { Nav::PAGE_SCRIPTS,    "terminal" },
            } },
            // CAT_HOME — direct item, no children
            { Nav::CAT_HOME, 0, {} },
            // CAT_EXTRA
            { Nav::CAT_EXTRA, 4, {
                { Nav::PAGE_APPEARANCE, "palette" },
                { Nav::PAGE_CREDITS,    "crown" },
                { Nav::PAGE_INFO,       "info" },
                { Nav::PAGE_DEBUG,      "bug" },
            } },
        };

        // ═══════════════════════════════════════════════════════════════
        //  STATE
        // ═══════════════════════════════════════════════════════════════
        struct CatState { bool expanded = false; float anim = 0.f; };
        static CatState s_catState[Nav::CAT_COUNT];
        static bool     s_inited = false;
        static int      s_lastPage = Nav::PAGE_NONE;
        static bool     s_dragging = false;

        inline void ExpandOnly(int keep) {
            for (int i = 0; i < Nav::CAT_COUNT; ++i)
                s_catState[i].expanded = (i == keep);
        }

        inline void Init() {
            int cat = Nav::CategoryOfPage(Nav::GetPage());
            if (cat < 0) cat = Nav::CAT_HOME;
            for (int i = 0; i < Nav::CAT_COUNT; ++i) {
                s_catState[i].expanded = (i == cat);
                s_catState[i].anim = (i == cat) ? 1.f : 0.f;
            }
            Nav::SetCategory(cat);
            s_lastPage = Nav::GetPage();
            s_inited = true;
        }

        inline bool CategoryHasPage(int cat, int page) {
            if (cat < 0 || cat >= Nav::CAT_COUNT) return false;
            const CategoryDef& def = kCategories[cat];
            for (int i = 0; i < def.count; ++i)
                if (def.pages[i].pageId == page) return true;
            return false;
        }

        inline int FirstPageOf(int cat) {
            if (cat < 0 || cat >= Nav::CAT_COUNT) return Nav::PAGE_HOME;
            const CategoryDef& def = kCategories[cat];
            return def.count > 0 ? def.pages[0].pageId : Nav::PAGE_HOME;
        }

        // ═══════════════════════════════════════════════════════════════
        //  GEOMETRY
        // ═══════════════════════════════════════════════════════════════
        inline bool IsHorizontal() {
            return UI::sidebarDock == DOCK_TOP || UI::sidebarDock == DOCK_BOTTOM;
        }

        inline ImVec2 RailSize() {
            ImVec2 shell = Menu::g_shellSize;
            if (shell.x < 80.f) shell.x = WINDOW_W_DEFAULT;
            if (shell.y < 80.f) shell.y = WINDOW_H_DEFAULT;

            if (IsHorizontal()) {
                float h = UI::sidebarCollapsed ? 46.f : 118.f;
                return ImVec2(shell.x, h);
            }
            float w = UI::sidebarCollapsed ? SIDEBAR_COLLAPSED
                : Anim::Clamp(UI::sidebarWidth, 168.f, 280.f);
            return ImVec2(w, shell.y);
        }

        inline ImVec2 DockedPos(ImVec2 size) {
            ImVec2 shell = Menu::g_shellPos;
            ImVec2 shellSize = Menu::g_shellSize;
            if (shellSize.x < 80.f) {
                shellSize = ImVec2(WINDOW_W_DEFAULT, WINDOW_H_DEFAULT);
                ImVec2 ds = ImGui::GetIO().DisplaySize;
                shell = ImVec2((ds.x - shellSize.x) * 0.5f,
                    (ds.y - shellSize.y) * 0.5f);
            }

            float gap = Anim::Clamp(UI::sidebarGap, 4.f, 40.f);
            ImVec2 pos(0.f, 0.f);
            switch (UI::sidebarDock) {
            case DOCK_RIGHT:
                pos = ImVec2(shell.x + shellSize.x + gap, shell.y);
                break;
            case DOCK_TOP:
                pos = ImVec2(shell.x, shell.y - gap - size.y);
                break;
            case DOCK_BOTTOM:
                pos = ImVec2(shell.x, shell.y + shellSize.y + gap);
                break;
            case DOCK_LEFT:
            default:
                pos = ImVec2(shell.x - gap - size.x, shell.y);
                break;
            }

            ImVec2 ds = ImGui::GetIO().DisplaySize;
            float maxX = ds.x - size.x - 4.f;
            float maxY = ds.y - size.y - 4.f;
            pos.x = Anim::Clamp(pos.x, 4.f, maxX > 4.f ? maxX : 4.f);
            pos.y = Anim::Clamp(pos.y, 4.f, maxY > 4.f ? maxY : 4.f);
            return pos;
        }

        inline int DockFromPoint(ImVec2 point) {
            ImVec2 shell = Menu::g_shellPos;
            ImVec2 shellSize = Menu::g_shellSize;
            if (shellSize.x < 80.f) shellSize = ImVec2(WINDOW_W_DEFAULT, WINDOW_H_DEFAULT);

            // Pick the nearest edge of the shell to the drag point, not just the
            // dominant axis: that is the side the rail will actually attach to.
            float dl = fabsf(point.x - shell.x);
            float dr = fabsf(point.x - (shell.x + shellSize.x));
            float dt = fabsf(point.y - shell.y);
            float db = fabsf(point.y - (shell.y + shellSize.y));

            int dock = DOCK_LEFT;
            float best = dl;
            if (dr < best) { best = dr; dock = DOCK_RIGHT; }
            if (dt < best) { best = dt; dock = DOCK_TOP; }
            if (db < best) { best = db; dock = DOCK_BOTTOM; }
            return dock;
        }

        inline void DrawDropHint(int dock) {
            ImDrawList* fg = ImGui::GetForegroundDrawList();
            ImVec2 p = Menu::g_shellPos;
            ImVec2 s = Menu::g_shellSize;
            if (s.x < 80.f) s = ImVec2(WINDOW_W_DEFAULT, WINDOW_H_DEFAULT);
            ImU32 accent = Col::Accent();
            const float th = 5.f;
            ImVec2 a(0, 0), b(0, 0);
            switch (dock) {
            case DOCK_RIGHT:
                a = ImVec2(p.x + s.x - th, p.y + 12.f);
                b = ImVec2(p.x + s.x, p.y + s.y - 12.f);
                break;
            case DOCK_TOP:
                a = ImVec2(p.x + 12.f, p.y);
                b = ImVec2(p.x + s.x - 12.f, p.y + th);
                break;
            case DOCK_BOTTOM:
                a = ImVec2(p.x + 12.f, p.y + s.y - th);
                b = ImVec2(p.x + s.x - 12.f, p.y + s.y);
                break;
            case DOCK_LEFT:
            default:
                a = ImVec2(p.x, p.y + 12.f);
                b = ImVec2(p.x + th, p.y + s.y - 12.f);
                break;
            }
            for (int i = 4; i >= 1; --i) {
                float e = (float)i * 1.5f;
                fg->AddRectFilled(ImVec2(a.x - e, a.y - e), ImVec2(b.x + e, b.y + e),
                    Col::A(accent, 12), 4.f + e);
            }
            fg->AddRectFilled(a, b, Col::A(accent, 190), 3.f);
        }

        // ═══════════════════════════════════════════════════════════════
        //  SMALL BUILDING BLOCKS
        // ═══════════════════════════════════════════════════════════════
        inline void Chevron(ImDrawList* dl, ImVec2 c, float size, float angle,
            ImU32 col, float thick = 1.4f) {
            float s = size * 0.5f;
            float ca = cosf(angle), sa = sinf(angle);
            auto R = [&](float x, float y) {
                return ImVec2(c.x + x * ca - y * sa, c.y + x * sa + y * ca);
            };
            dl->AddLine(R(-s, -s * 0.55f), R(0, s * 0.45f), col, thick);
            dl->AddLine(R(0, s * 0.45f), R(s, -s * 0.55f), col, thick);
        }

        inline void RailCaption(ImDrawList* dl, float x, float y, float w,
            const char* text) {
            ImU32 accent = Col::Accent();
            dl->AddCircleFilled(ImVec2(x + 4.f, y + 6.f), 2.f,
                Col::A(accent, 210), 10);
            Text(F_Semi(), FS_Small(), ImVec2(x + 12.f, y),
                Col::F4(TEXT_MUTED), text);
            TextRight(F_Small(), FS_Small(), x + w, y, Col::A(accent, 140), "V7");
        }

        inline void StatusDot(ImDrawList* dl, ImVec2 c, int page, float alpha = 1.f) {
            if (!UI::showDevBadges) return;
            Dev::Status st = Dev::StatusOf(page);
            if (st == Dev::READY) return;
            dl->AddCircleFilled(c, 2.4f,
                Col::A(Dev::StatusColor(st), (int)(alpha * 235.f)), 10);
        }

        inline void NavRow(ImDrawList* dl, ImVec2 p, float w, float h,
            const char* icon, const char* label, bool selected, bool hovered,
            float hv, float childAlpha = 1.f, bool chevron = false,
            float chevronAngle = 0.f, bool showIcon = true, bool showLabel = true,
            int page = Nav::PAGE_NONE) {
            ImU32 accent = Col::Accent();
            if (selected) {
                dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h),
                    Col::A(accent, (int)(childAlpha * 24.f)), 7.f);
                dl->AddRectFilledMultiColor(
                    ImVec2(p.x + RADIUS_SMALL, p.y),
                    ImVec2(p.x + w * 0.72f, p.y + h),
                    Col::A(accent, (int)(childAlpha * 20.f)),
                    IM_COL32(255, 255, 255, 0),
                    IM_COL32(255, 255, 255, 0),
                    Col::A(accent, (int)(childAlpha * 8.f)));
                dl->AddRectFilled(ImVec2(p.x - 1.f, p.y + 4.f),
                    ImVec2(p.x + 1.f, p.y + h - 4.f),
                    Col::A(accent, (int)(childAlpha * 255.f)), 1.f);
            }
            else if (hv > 0.01f) {
                dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h),
                    IM_COL32(255, 255, 255, (int)(childAlpha * (6.f + hv * 8.f))),
                    7.f);
            }

            ImU32 iconCol = selected
                ? Col::A(accent, (int)(childAlpha * 255.f))
                : Anim::MixCol(
                    IM_COL32(188, 193, 205, (int)(childAlpha * 240.f)),
                    Col::A(accent, (int)(childAlpha * 210.f)), hv);

            float textX = p.x + 10.f;
            if (showIcon) {
                float ix = showLabel ? p.x + 9.f : p.x + (w - 12.f) * 0.5f;
                Icons::IconDraw(icon, ix, p.y + (h - 12.f) * 0.5f, 12.f, iconCol);
                textX = p.x + 27.f;
            }
            if (showLabel) {
                ImU32 tCol = selected
                    ? Col::F4(TEXT_PRIMARY)
                    : Anim::MixCol(
                        IM_COL32(202, 207, 218, (int)(childAlpha * 248.f)),
                        Col::F4(TEXT_PRIMARY), hv * 0.7f);
                Text(selected ? F_Medium() : F_Body(), FS_Body(),
                    ImVec2(textX, p.y + (h - FS_Body()) * 0.5f), tCol, label);
            }
            if (page != Nav::PAGE_NONE)
                StatusDot(dl, ImVec2(p.x + w - (chevron ? 28.f : 12.f),
                    p.y + h * 0.5f), page, childAlpha);
            if (chevron) {
                float cx = p.x + w - 15.f;
                float cy = p.y + h * 0.5f;
                Chevron(dl, ImVec2(cx, cy), 8.f, chevronAngle,
                    Anim::MixCol(Col::F4(TEXT_MUTED), Col::A(accent, 210), hv),
                    1.5f);
            }
        }

        // ═══════════════════════════════════════════════════════════════
        //  HEADER — drag handle, caption, quick actions
        // ═══════════════════════════════════════════════════════════════
        inline void Header(ImDrawList* dl, ImVec2 wp, float railW, bool horizontal,
            bool collapsed) {
            ImU32 accent = Col::Accent();
            const float cy = wp.y + 17.f;
            const float dragW = horizontal ? (railW - 108.f) : (railW - 40.f);

            // grip + caption
            ImGui::SetCursorScreenPos(ImVec2(wp.x + 6.f, wp.y + 5.f));
            ImGui::InvisibleButton("##rail_drag", ImVec2(dragW > 20.f ? dragW : 20.f, 24.f));
            bool hov = ImGui::IsItemHovered();
            if (hov) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
            if (hov && !s_dragging)
                ImGui::SetTooltip("%s", Lang::T("sidebar.drag"));

            if (ImGui::IsItemActive()) {
                s_dragging = true;
                ImGuiIO& io = ImGui::GetIO();
                ImVec2 cur = ImGui::GetWindowPos();
                ImGui::SetWindowPos(ImVec2(cur.x + io.MouseDelta.x,
                    cur.y + io.MouseDelta.y));
            }

            if (s_dragging && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
                ImVec2 cur = ImGui::GetWindowPos();
                ImVec2 size = ImGui::GetWindowSize();
                UI::sidebarDock = DockFromPoint(
                    ImVec2(cur.x + size.x * 0.5f, cur.y + size.y * 0.5f));
                s_dragging = false;
            }

            Icons::IconDrawCenter("grip", wp.x + 15.f, cy, 12.f,
                Anim::MixCol(Col::F4(TEXT_MUTED), Col::A(accent, 210), hov ? 1.f : 0.f));
            if (!collapsed) {
                Text(F_Semi(), FS_Small(), ImVec2(wp.x + 27.f, cy - 5.f),
                    Col::F4(TEXT_MUTED), Lang::T("sidebar.navigation"));
            }

            // right-hand actions
            float bx = wp.x + railW - 30.f;
            if (UI::sidebarShowSearch) {
                ImGui::SetCursorScreenPos(ImVec2(bx, wp.y + 6.f));
                if (IconBtn("##rail_search", "search", 22.f,
                    Lang::T("sidebar.search_tip")))
                    Search::Toggle();
                bx -= 24.f;
            }
            ImGui::SetCursorScreenPos(ImVec2(bx, wp.y + 6.f));
            if (IconBtn("##rail_collapse", "panel-left", 22.f,
                collapsed ? Lang::T("sidebar.expand") : Lang::T("sidebar.collapse")))
                UI::sidebarCollapsed = !UI::sidebarCollapsed;
        }

        // ═══════════════════════════════════════════════════════════════
        //  VERTICAL RAIL
        // ═══════════════════════════════════════════════════════════════
        inline void RenderVertical(ImDrawList* dl, ImVec2 wp, ImVec2 wMax,
            float railW, float railH, float t) {
            const bool collapsed = UI::sidebarCollapsed;
            const bool showIcons = UI::sidebarShowIcons;
            const bool showLabels = UI::sidebarShowLabels && !collapsed;
            const float pad = 8.f;
            const float innerW = railW - pad * 2.f;
            ImU32 accent = Col::Accent();

            float y = wp.y + 34.f;

            // search
            if (!collapsed && UI::sidebarShowSearch) {
                ImGui::SetCursorScreenPos(ImVec2(wp.x + pad, y));
                ImGui::InvisibleButton("##rail_search_pill", ImVec2(innerW, 29.f));
                bool sh = ImGui::IsItemHovered();
                bool sc = ImGui::IsItemClicked();
                float shv = Anim::HoverAnim(ImGui::GetID("##rail_search_pill"), sh);
                if (sc) Search::Toggle();

                ImVec2 sp(wp.x + pad, y);
                ImVec2 se(sp.x + innerW, sp.y + 29.f);
                dl->AddRectFilled(sp, se,
                    Anim::MixCol(Col::A(IM_COL32(255, 255, 255, 255), 6),
                        Col::A(IM_COL32(255, 255, 255, 255), 11), shv), 9.f);
                dl->AddRect(sp, se,
                    Anim::MixCol(Col::F4(BORDER_DEFAULT),
                        Col::A(accent, 100), shv), 9.f, 0, 1.f);
                Icons::IconDrawCenter("search", sp.x + 15.f, sp.y + 14.5f,
                    13.f, Col::F4(TEXT_MUTED));
                Text(F_Body(), FS_Small(), ImVec2(sp.x + 28.f, sp.y + 8.f),
                    Col::F4(TEXT_MUTED), Lang::T("sidebar.search"));
                TextRight(F_Semi(), 10.f, se.x - 9.f, sp.y + 8.5f,
                    Col::A(accent, 150), Lang::T("sidebar.hotkey"));
                y += 36.f;
            }

            // home
            {
                const float H = 31.f;
                ImGui::SetCursorScreenPos(ImVec2(wp.x + pad, y));
                ImGui::PushID("rail_home");
                ImGui::InvisibleButton("##home", ImVec2(innerW, H));
                bool hov = ImGui::IsItemHovered();
                bool clk = ImGui::IsItemClicked();
                float hv = Anim::HoverAnim(ImGui::GetID("##home"), hov);
                ImGui::PopID();
                bool sel = Nav::GetPage() == Nav::PAGE_HOME;
                if (clk) { Nav::SetPage(Nav::PAGE_HOME); Nav::SetCategory(Nav::CAT_HOME); }
                if (collapsed) {
                    ImVec2 c(wp.x + railW * 0.5f, y + H * 0.5f);
                    if (sel) dl->AddRectFilled(ImVec2(c.x - 18.f, c.y - 15.f),
                        ImVec2(c.x + 18.f, c.y + 15.f), Col::A(accent, 24), 9.f);
                    Icons::IconDrawCenter("home", c.x, c.y, 16.f,
                        sel ? Col::A(accent, 255) : Col::F4(TEXT_MUTED));
                    if (hov) ImGui::SetTooltip("%s", Nav::PageLabel(Nav::PAGE_HOME));
                }
                else {
                    NavRow(dl, ImVec2(wp.x + pad, y), innerW, H, "home",
                        Nav::PageLabel(Nav::PAGE_HOME), sel, hov, hv, 1.f,
                        false, 0.f, showIcons, showLabels, Nav::PAGE_HOME);
                }
                y += H + 4.f;
            }

            // pinned
            if (!collapsed && UI::sidebarShowPinned && Nav::PinnedCount() > 0) {
                RailCaption(dl, wp.x + pad, y, innerW, Lang::T("sidebar.pinned"));
                y += 19.f;
                int shown = 0;
                for (int i = 0; i < Nav::PinnedCount() && shown < 5; ++i) {
                    int pg = Nav::PinnedAt(i);
                    if (pg == Nav::PAGE_HOME) continue;
                    ++shown;
                    const float H = 24.f;
                    ImGui::SetCursorScreenPos(ImVec2(wp.x + pad, y));
                    ImGui::PushID(900 + pg);
                    ImGui::InvisibleButton("##pin", ImVec2(innerW, H));
                    bool hov = ImGui::IsItemHovered();
                    bool clk = ImGui::IsItemClicked();
                    bool rclk = ImGui::IsItemClicked(ImGuiMouseButton_Right);
                    float hv = Anim::HoverAnim(ImGui::GetID("##pin"), hov);
                    ImGui::PopID();
                    bool sel = Nav::GetPage() == pg;
                    if (clk) Nav::SetPage(pg);
                    if (rclk) Nav::UnpinPage(pg);
                    NavRow(dl, ImVec2(wp.x + pad + 4.f, y), innerW - 4.f, H,
                        Nav::PageIcon(pg), Nav::PageLabel(pg), sel, hov, hv,
                        1.f, false, 0.f, showIcons, showLabels, pg);
                    y += H + 1.f;
                }
                y += 5.f;
            }

            // category tree
            const float PROF_H = UI::sidebarShowProfile
                ? (collapsed ? 44.f : 58.f) : 0.f;
            float navH = wMax.y - y - PROF_H - 8.f;
            if (navH < 48.f) navH = 48.f;

            ImGui::SetCursorScreenPos(ImVec2(wp.x, y));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
            ImGui::BeginChild("##rail_nav", ImVec2(railW, navH),
                ImGuiChildFlags_None, ImGuiWindowFlags_None);

            ImDrawList* ndl = ImGui::GetWindowDrawList();
            float sp = Anim::Speed();
            float dt = Anim::g_kit.dt;
            const float CAT_H = 28.f;
            const float ITEM_H = 23.f;

            for (int c = 0; c < Nav::CAT_COUNT; ++c) {
                if (c == Nav::CAT_HOME) continue;
                auto& st = s_catState[c];
                const auto& cat = kCategories[c];
                if (cat.count <= 0) continue;

                st.anim = Anim::Damp(st.anim, st.expanded ? 1.f : 0.f, sp, dt);
                if (st.anim < 0.001f) st.anim = 0.f;
                if (st.anim > 0.999f) st.anim = 1.f;

                bool hasActive = CategoryHasPage(c, Nav::GetPage());

                if (collapsed) {
                    const float H = 33.f;
                    ImVec2 cp = ImGui::GetCursorScreenPos();
                    ImGui::PushID(1000 + c);
                    ImGui::InvisibleButton("##catc", ImVec2(railW, H));
                    bool ch = ImGui::IsItemHovered();
                    bool cc = ImGui::IsItemClicked();
                    float chv = Anim::HoverAnim(ImGui::GetID("##catc"), ch);
                    ImGui::PopID();
                    if (cc) {
                        ExpandOnly(c);
                        Nav::SetCategory(c);
                        Nav::SetPage(FirstPageOf(c));
                    }
                    ImVec2 ctr(wp.x + railW * 0.5f, cp.y + H * 0.5f);
                    if (hasActive)
                        dl->AddRectFilled(ImVec2(ctr.x - 18.f, ctr.y - 14.f),
                            ImVec2(ctr.x + 18.f, ctr.y + 14.f),
                            Col::A(accent, 24), 9.f);
                    else if (chv > 0.01f)
                        dl->AddRectFilled(ImVec2(ctr.x - 18.f, ctr.y - 14.f),
                            ImVec2(ctr.x + 18.f, ctr.y + 14.f),
                            Col::A(IM_COL32(255, 255, 255, 255),
                                (int)(chv * 10.f)), 9.f);
                    Icons::IconDrawCenter(cat.count > 0 ? Nav::CategoryIcon(c) : "circle",
                        ctr.x, ctr.y, 16.f,
                        hasActive ? Col::A(accent, 255)
                        : Anim::MixCol(Col::F4(TEXT_MUTED), Col::F4(TEXT_PRIMARY), chv));
                    if (ch) ImGui::SetTooltip("%s", Nav::CategoryLabel(c));
                    continue;
                }

                // category row
                ImGui::SetCursorPosX(7.f);
                ImVec2 hp = ImGui::GetCursorScreenPos();
                float rowW = ImGui::GetContentRegionAvail().x;
                ImGui::PushID(1000 + c);
                ImGui::InvisibleButton("##cat", ImVec2(rowW, CAT_H));
                bool clicked = ImGui::IsItemClicked();
                bool hovered = ImGui::IsItemHovered();
                float chv = Anim::HoverAnim(ImGui::GetID("##cat"), hovered);
                ImGui::PopID();

                if (clicked) {
                    if (st.expanded) st.expanded = false;
                    else { ExpandOnly(c); st.expanded = true; }
                }

                if (hasActive) {
                    ndl->AddRectFilled(hp, ImVec2(hp.x + rowW, hp.y + CAT_H),
                        Col::A(accent, 16), 7.f);
                    ndl->AddRectFilled(ImVec2(hp.x, hp.y + 6.f),
                        ImVec2(hp.x + 2.f, hp.y + CAT_H - 6.f),
                        Col::A(accent, (int)(170.f + 85.f * st.anim)), 1.f);
                }
                else if (hovered || st.expanded) {
                    ndl->AddRectFilled(hp, ImVec2(hp.x + rowW, hp.y + CAT_H),
                        IM_COL32(255, 255, 255, (int)(hovered ? 8.f : 5.f)), 7.f);
                }

                ImU32 catIconCol = hasActive ? Col::A(accent, 255)
                    : Anim::MixCol(Col::F4(TEXT_MUTED), Col::F4(TEXT_SECONDARY), chv);
                float labelX = hp.x + 11.f;
                if (showIcons) {
                    Icons::IconDraw(Nav::CategoryIcon(c), hp.x + 11.f,
                        hp.y + (CAT_H - 13.f) * 0.5f, 13.f, catIconCol);
                    labelX = hp.x + 31.f;
                }
                if (showLabels) {
                    Text(hasActive ? F_Semi() : F_Medium(), FS_Body(),
                        ImVec2(labelX, hp.y + (CAT_H - FS_Body()) * 0.5f),
                        Col::F4(hasActive ? TEXT_PRIMARY : TEXT_SECONDARY),
                        Nav::CategoryLabel(c));
                }

                float chevX = hp.x + rowW - 15.f;
                float chevY = hp.y + CAT_H * 0.5f;
                float angle = (1.f - Anim::Ease::OutCubic(st.anim)) *
                    (-3.14159265f * 0.5f);
                Chevron(ndl, ImVec2(chevX, chevY), 8.f, angle,
                    Anim::MixCol(Col::F4(TEXT_MUTED), Col::A(accent, 210), chv),
                    1.5f);

                ImGui::Dummy(ImVec2(rowW, 2.f));

                // pages
                if (st.anim > 0.001f) {
                    for (int i = 0; i < cat.count; ++i) {
                        int pid = cat.pages[i].pageId;
                        float aA = st.anim;
                        float ih = ITEM_H * aA;
                        if (ih < 2.f) continue;

                        ImGui::SetCursorPosX(14.f);
                        ImVec2 ip = ImGui::GetCursorScreenPos();
                        float iw = ImGui::GetContentRegionAvail().x - 7.f;
                        if (iw < 10.f) iw = 10.f;

                        ImGui::PushID(pid);
                        ImGui::InvisibleButton("##pg", ImVec2(iw, ih));
                        bool pClk = ImGui::IsItemClicked() && aA > 0.5f;
                        bool pHov = ImGui::IsItemHovered() && aA > 0.5f;
                        float phv = Anim::HoverAnim(ImGui::GetID("##pg"), pHov);
                        ImGui::PopID();

                        bool sel = (Nav::GetPage() == pid);
                        if (pClk && !sel) { Nav::SetPage(pid); Nav::SetCategory(c); }

                        ndl->AddRectFilled(
                            ImVec2(ip.x - 6.f, ip.y),
                            ImVec2(ip.x - 5.f, ip.y + ih),
                            Col::A(IM_COL32(255, 255, 255, 255), (int)(aA * 12.f)),
                            1.f);

                        NavRow(ndl, ip, iw, ih, cat.pages[i].iconName,
                            Nav::PageLabel(pid), sel, pHov, phv, aA,
                            false, 0.f, showIcons, showLabels, pid);
                    }
                }
                ImGui::Dummy(ImVec2(0, 5.f));
            }

            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();

            // profile
            if (UI::sidebarShowProfile && !collapsed) {
                const float PROF_W = railW - 16.f;
                ImVec2 pp(wp.x + 8.f, wMax.y - PROF_H - 6.f);
                ImVec2 psz(PROF_W, PROF_H);

                ImGui::SetCursorScreenPos(pp);
                ImGui::PushID("profile_btn");
                ImGui::InvisibleButton("##prof", psz);
                bool pHovB = ImGui::IsItemHovered();
                bool pClk = ImGui::IsItemClicked();
                float pHv = Anim::HoverAnim(ImGui::GetID("##prof"), pHovB);
                ImGui::PopID();

                if (pClk) Menu::User::ShowProfileMenu = true;

                dl->AddRectFilled(pp, ImVec2(pp.x + psz.x, pp.y + psz.y),
                    Anim::MixCol(IM_COL32(255, 255, 255, 8),
                        IM_COL32(255, 255, 255, 15), pHv), 9.f);
                dl->AddRect(pp, ImVec2(pp.x + psz.x, pp.y + psz.y),
                    Anim::MixCol(Col::F4(BORDER_DEFAULT), Col::A(accent, 110), pHv),
                    9.f, 0, 1.f);
                dl->AddRectFilledMultiColor(
                    ImVec2(pp.x + 9.f, pp.y),
                    ImVec2(pp.x + psz.x - 9.f, pp.y + psz.y * 0.55f),
                    Col::A(accent, (int)(8.f + pHv * 10.f)),
                    IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0),
                    IM_COL32(255, 255, 255, 0));

                const float AV = 32.f;
                ImVec2 avp(pp.x + 12.f, pp.y + (PROF_H - AV) * 0.5f);
                if (Menu::User::Avatar) {
                    dl->AddImageRounded(Menu::User::Avatar, avp,
                        ImVec2(avp.x + AV, avp.y + AV), ImVec2(0, 0), ImVec2(1, 1),
                        IM_COL32_WHITE, 8.f);
                }
                else {
                    dl->AddRectFilled(avp, ImVec2(avp.x + AV, avp.y + AV),
                        Col::A(accent, 235), 8.f);
                    char ini[2] = { Menu::User::Name[0], 0 };
                    ImVec2 ts = CalcText(F_Semi(), 15.f, ini);
                    Text(F_Semi(), 15.f,
                        ImVec2(avp.x + (AV - ts.x) * 0.5f, avp.y + (AV - ts.y) * 0.5f),
                        IM_COL32(22, 18, 15, 255), ini);
                }
                dl->AddRect(avp, ImVec2(avp.x + AV, avp.y + AV),
                    Col::A(accent, (int)(90.f + pHv * 120.f)), 8.f, 0, 1.f);
                dl->AddCircleFilled(ImVec2(avp.x + AV - 3.f, avp.y + AV - 3.f),
                    4.2f, IM_COL32(18, 20, 25, 255), 12);
                dl->AddCircleFilled(ImVec2(avp.x + AV - 3.f, avp.y + AV - 3.f),
                    2.6f, Col::F4(COLOR_SUCCESS), 12);

                float nx = avp.x + AV + 9.f;
                char nm[24];
                snprintf(nm, sizeof(nm), "%.14s", Menu::User::Name);
                Text(F_Semi(), FS_Body(), ImVec2(nx, pp.y + 12.f),
                    Col::F4(TEXT_PRIMARY), nm);
                ImVec2 planSz = CalcText(F_Medium(), FS_Small(), Menu::User::Plan);
                float badgeW = planSz.x + 14.f;
                float badgeY = pp.y + 29.f;
                dl->AddRectFilled(ImVec2(nx, badgeY),
                    ImVec2(nx + badgeW, badgeY + 15.f), Col::A(accent, 28), 5.f);
                dl->AddRect(ImVec2(nx, badgeY),
                    ImVec2(nx + badgeW, badgeY + 15.f), Col::A(accent, 80), 5.f, 0, 1.f);
                Text(F_Medium(), FS_Small(), ImVec2(nx + 7.f, badgeY + 2.5f),
                    Col::A(accent, 245), Menu::User::Plan);
                Chevron(dl, ImVec2(pp.x + psz.x - 13.f, pp.y + PROF_H * 0.5f),
                    7.f, -3.14159265f * 0.5f,
                    Anim::MixCol(Col::F4(TEXT_MUTED), Col::A(accent, 200), pHv), 1.4f);
            }
            else if (UI::sidebarShowProfile && collapsed) {
                const float AV = 32.f;
                ImVec2 avp(wp.x + (railW - AV) * 0.5f,
                    wMax.y - AV - 8.f);
                ImGui::SetCursorScreenPos(avp);
                ImGui::PushID("profile_mini");
                ImGui::InvisibleButton("##prof", ImVec2(AV, AV));
                bool hov = ImGui::IsItemHovered();
                bool clk = ImGui::IsItemClicked();
                ImGui::PopID();
                if (clk) Menu::User::ShowProfileMenu = true;
                if (Menu::User::Avatar)
                    dl->AddImageRounded(Menu::User::Avatar, avp,
                        ImVec2(avp.x + AV, avp.y + AV), ImVec2(0, 0), ImVec2(1, 1),
                        IM_COL32_WHITE, 9.f);
                else {
                    dl->AddRectFilled(avp, ImVec2(avp.x + AV, avp.y + AV),
                        Col::A(accent, 235), 9.f);
                    char ini[2] = { Menu::User::Name[0], 0 };
                    ImVec2 ts = CalcText(F_Semi(), 15.f, ini);
                    Text(F_Semi(), 15.f,
                        ImVec2(avp.x + (AV - ts.x) * 0.5f, avp.y + (AV - ts.y) * 0.5f),
                        IM_COL32(22, 18, 15, 255), ini);
                }
                if (hov) ImGui::SetTooltip("%s · %s", Menu::User::Name,
                    Menu::User::Plan);
            }
        }

        // ═══════════════════════════════════════════════════════════════
        //  HORIZONTAL RAIL — top / bottom dock
        // ═══════════════════════════════════════════════════════════════
        inline void RenderHorizontal(ImDrawList* dl, ImVec2 wp, ImVec2 wMax,
            float railW, float railH, float t) {
            const bool collapsed = UI::sidebarCollapsed;
            const bool showIcons = UI::sidebarShowIcons;
            const bool showLabels = UI::sidebarShowLabels && !collapsed;
            ImU32 accent = Col::Accent();

            if (collapsed) {
                float x = wp.x + 8.f;
                float cy = wp.y + railH * 0.5f;
                const float H = 28.f;

                // home
                ImGui::SetCursorScreenPos(ImVec2(x, cy - H * 0.5f));
                ImGui::PushID("h_home");
                ImGui::InvisibleButton("##home", ImVec2(H, H));
                bool hov = ImGui::IsItemHovered();
                bool clk = ImGui::IsItemClicked();
                ImGui::PopID();
                bool sel = Nav::GetPage() == Nav::PAGE_HOME;
                if (clk) Nav::SetPage(Nav::PAGE_HOME);
                if (sel) dl->AddRectFilled(ImVec2(x, cy - H * 0.5f),
                    ImVec2(x + H, cy + H * 0.5f), Col::A(accent, 24), 8.f);
                Icons::IconDrawCenter("home", x + H * 0.5f, cy, 15.f,
                    sel ? Col::A(accent, 255) : Col::F4(TEXT_MUTED));
                if (hov) ImGui::SetTooltip("%s", Nav::PageLabel(Nav::PAGE_HOME));
                x += H + 5.f;

                for (int c = 0; c < Nav::CAT_COUNT; ++c) {
                    if (c == Nav::CAT_HOME) continue;
                    const auto& cat = kCategories[c];
                    if (cat.count <= 0) continue;
                    ImGui::SetCursorScreenPos(ImVec2(x, cy - H * 0.5f));
                    ImGui::PushID(5000 + c);
                    ImGui::InvisibleButton("##hcat", ImVec2(H, H));
                    bool hovC = ImGui::IsItemHovered();
                    bool clkC = ImGui::IsItemClicked();
                    ImGui::PopID();
                    if (clkC) {
                        UI::sidebarCollapsed = false;
                        ExpandOnly(c);
                        Nav::SetCategory(c);
                        Nav::SetPage(FirstPageOf(c));
                    }
                    bool active = CategoryHasPage(c, Nav::GetPage());
                    if (active) dl->AddRectFilled(ImVec2(x, cy - H * 0.5f),
                        ImVec2(x + H, cy + H * 0.5f), Col::A(accent, 24), 8.f);
                    Icons::IconDrawCenter(Nav::CategoryIcon(c), x + H * 0.5f, cy,
                        15.f, active ? Col::A(accent, 255) : Col::F4(TEXT_MUTED));
                    if (hovC) ImGui::SetTooltip("%s", Nav::CategoryLabel(c));
                    x += H + 5.f;
                }

                // expand at the right edge
                ImGui::SetCursorScreenPos(ImVec2(wMax.x - 34.f, cy - 13.f));
                if (IconBtn("##h_expand", "panel-left", 26.f,
                    Lang::T("sidebar.expand")))
                    UI::sidebarCollapsed = false;
                return;
            }

            // expanded — category row + page row
            const float rowY0 = wp.y + 32.f;
            const float rowH = 28.f;

            ImGui::SetCursorScreenPos(ImVec2(wp.x + 8.f, rowY0));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
            ImGui::BeginChild("##h_cats", ImVec2(railW - 16.f, rowH),
                ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);

            for (int c = 0; c < Nav::CAT_COUNT; ++c) {
                if (c == Nav::CAT_HOME) continue;
                const auto& cat = kCategories[c];
                if (cat.count <= 0) continue;
                if (c != Nav::CAT_AIMBOT) ImGui::SameLine(0, 4.f);

                ImGui::PushID(6000 + c);
                ImVec2 p = ImGui::GetCursorScreenPos();
                const char* label = Nav::CategoryLabel(c);
                float cw = (showLabels ? CalcText(F_Medium(), FS_Body(), label).x : 0.f)
                    + (showIcons ? 28.f : 0.f) + 18.f;
                if (!showLabels && showIcons) cw = 34.f;
                ImGui::InvisibleButton("##hc", ImVec2(cw, rowH - 4.f));
                bool hov = ImGui::IsItemHovered();
                bool clk = ImGui::IsItemClicked();
                float hv = Anim::HoverAnim(ImGui::GetID("##hc"), hov);
                ImGui::PopID();

                bool active = CategoryHasPage(c, Nav::GetPage());
                if (clk) {
                    ExpandOnly(c);
                    Nav::SetCategory(c);
                    if (!active) Nav::SetPage(FirstPageOf(c));
                }

                ImVec2 e(p.x + cw, p.y + rowH - 4.f);
                dl->AddRectFilled(p, e,
                    active ? Col::A(accent, 26)
                    : Anim::MixCol(IM_COL32(255, 255, 255, 4),
                        IM_COL32(255, 255, 255, 10), hv), 9.f);
                dl->AddRect(p, e,
                    active ? Col::A(accent, 100)
                    : Col::F4(BORDER_DEFAULT), 9.f, 0, 1.f);
                if (showIcons)
                    Icons::IconDrawCenter(Nav::CategoryIcon(c),
                        p.x + (showLabels ? 15.f : cw * 0.5f),
                        p.y + (rowH - 4.f) * 0.5f, 13.f,
                        active ? Col::A(accent, 250) : Col::F4(TEXT_MUTED));
                if (showLabels)
                    Text(F_Medium(), FS_Body(),
                        ImVec2(p.x + 28.f, p.y + (rowH - 4.f - FS_Body()) * 0.5f),
                        active ? Col::F4(TEXT_PRIMARY) : Col::F4(TEXT_SECONDARY),
                        label);
                if (hov) ImGui::SetTooltip("%s", label);
            }
            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();

            // page row
            int cat = Nav::GetCategory();
            if (cat < 0 || cat >= Nav::CAT_COUNT || kCategories[cat].count <= 0)
                cat = Nav::CAT_EXTRA;

            ImGui::SetCursorScreenPos(ImVec2(wp.x + 8.f, rowY0 + rowH + 4.f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
            ImGui::BeginChild("##h_pages", ImVec2(railW - 16.f, rowH),
                ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);

            const auto& pages = kCategories[cat];
            for (int i = 0; i < pages.count; ++i) {
                int pid = pages.pages[i].pageId;
                if (i) ImGui::SameLine(0, 4.f);
                ImGui::PushID(7000 + pid);
                ImVec2 p = ImGui::GetCursorScreenPos();
                const char* label = Nav::PageLabel(pid);
                float cw = (showLabels ? CalcText(F_Medium(), FS_Body(), label).x : 0.f)
                    + (showIcons ? 28.f : 0.f) + 18.f;
                if (!showLabels && showIcons) cw = 34.f;
                ImGui::InvisibleButton("##hp", ImVec2(cw, rowH - 4.f));
                bool hov = ImGui::IsItemHovered();
                bool clk = ImGui::IsItemClicked();
                float hv = Anim::HoverAnim(ImGui::GetID("##hp"), hov);
                ImGui::PopID();

                bool sel = Nav::GetPage() == pid;
                if (clk) Nav::SetPage(pid);

                ImVec2 e(p.x + cw, p.y + rowH - 4.f);
                dl->AddRectFilled(p, e,
                    sel ? Col::A(accent, 26)
                    : Anim::MixCol(IM_COL32(255, 255, 255, 4),
                        IM_COL32(255, 255, 255, 10), hv), 9.f);
                dl->AddRect(p, e,
                    sel ? Col::A(accent, 100)
                    : Col::F4(BORDER_DEFAULT), 9.f, 0, 1.f);
                if (showIcons)
                    Icons::IconDrawCenter(pages.pages[i].iconName,
                        p.x + (showLabels ? 15.f : cw * 0.5f),
                        p.y + (rowH - 4.f) * 0.5f, 13.f,
                        sel ? Col::A(accent, 250) : Col::F4(TEXT_MUTED));
                if (showLabels)
                    Text(F_Medium(), FS_Body(),
                        ImVec2(p.x + 28.f, p.y + (rowH - 4.f - FS_Body()) * 0.5f),
                        sel ? Col::F4(TEXT_PRIMARY) : Col::F4(TEXT_SECONDARY),
                        label);
                if (UI::showDevBadges && Dev::Flagged(pid))
                    dl->AddCircleFilled(ImVec2(e.x - 7.f, p.y + 7.f), 2.2f,
                        Col::A(Dev::StatusColor(Dev::StatusOf(pid)), 240), 8);
                if (hov) ImGui::SetTooltip("%s", label);
            }
            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();
        }

        // ═══════════════════════════════════════════════════════════════
        //  RENDER — separate window, docked or floating
        // ═══════════════════════════════════════════════════════════════
        inline void Render(bool open, float dt) {
            (void)dt;
            if (!open) { s_dragging = false; return; }
            if (!s_inited) Init();

            float alpha = Menu::g_openAnim;
            if (alpha <= 0.001f) return;

            // Follow the active page.
            {
                int page = Nav::GetPage();
                if (page != s_lastPage) {
                    int cat = Nav::CategoryOfPage(page);
                    if (cat >= 0) {
                        ExpandOnly(cat);
                        Nav::SetCategory(cat);
                    }
                    s_lastPage = page;
                }
            }

            const bool horizontal = IsHorizontal();
            ImVec2 size = RailSize();
            ImVec2 pos = DockedPos(size);

            if (!s_dragging)
                ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
            ImGui::SetNextWindowSize(size, ImGuiCond_Always);

            ImGuiWindowFlags flags =
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoFocusOnAppearing |
                ImGuiWindowFlags_NoBringToFrontOnFocus;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, RadWin());
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 3));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));

            ImGui::Begin("##KroshikRail", nullptr, flags);
            ImVec2 railPos(0.f, 0.f), railSize(size);
            {
                ImVec2 wp = ImGui::GetWindowPos();
                ImVec2 ws = ImGui::GetWindowSize();
                railPos = wp;
                railSize = ws;
                ImVec2 wMax(wp.x + ws.x, wp.y + ws.y);
                float t = Anim::g_kit.time;
                ImDrawList* dl = ImGui::GetWindowDrawList();
                ImU32 accent = Col::Accent();

                // surface
                const float RR = Anim::Clamp(Style::g_radiusWindow, 0.f, 28.f);
                SoftShadow(dl, wp, wMax, RR, 1.0f, 14);
                dl->AddRectFilled(wp, wMax, Col::F4(SURFACE_SIDEBAR, 0.985f), RR);
                dl->AddRectFilledMultiColor(
                    ImVec2(wp.x + RR, wp.y),
                    ImVec2(wMax.x - RR, wp.y + ws.y * 0.55f),
                    Col::A(accent, 10), IM_COL32(0, 0, 0, 0),
                    IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0));
                dl->AddRectFilledMultiColor(
                    ImVec2(wp.x + RR, wMax.y - 80.f),
                    ImVec2(wMax.x - RR, wMax.y),
                    IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0),
                    IM_COL32(0, 0, 0, 28), IM_COL32(0, 0, 0, 28));
                dl->AddRect(wp, wMax, Col::F4(BORDER_DEFAULT), RR, 0, 1.f);

                // accent wash at the top of the rail — inset so the rounded
                // corners stay clean.
                {
                    float pulse = 0.55f + 0.45f * sinf(t * 0.55f);
                    dl->AddRectFilledMultiColor(
                        ImVec2(wp.x + RR, wp.y + RR),
                        ImVec2(wMax.x - RR, wp.y + 66.f),
                        Col::A(accent, (int)(10.f * pulse)),
                        Col::A(accent, (int)(4.f * pulse)),
                        IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0));
                }

                Header(dl, wp, ws.x, horizontal, UI::sidebarCollapsed);

                if (horizontal)
                    RenderHorizontal(dl, wp, wMax, ws.x, ws.y, t);
                else
                    RenderVertical(dl, wp, wMax, ws.x, ws.y, t);
            }
            ImGui::End();

            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(5);

            if (s_dragging) {
                // Use the rectangle captured inside the window: after End() the
                // current window is no longer the rail.
                DrawDropHint(DockFromPoint(
                    ImVec2(railPos.x + railSize.x * 0.5f,
                        railPos.y + railSize.y * 0.5f)));
            }
        }

    } // namespace Sidebar
} // namespace Menu
