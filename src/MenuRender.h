// MenuRender.h — Kroshik v7 · Obsidian Atelier shell
// Deep graphite glass, mesh aurora, hairline borders and a titlebar that
// exposes the live logo slot used by the splash animation. The interface is
// a fictional, local-only parody: it never reads game memory or calls game
// functions, the bindings below only move bools.
#pragma once
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuWidgets.h"
#include "MenuSidebar.h"
#include "MenuSearch.h"
#include "MenuPreview.h"
#include "MenuPages.h"
#include "MenuPerf.h"
#include "MenuNav.h"
#include "MenuLang.h"
#include "MenuIcons.h"
#include "Menu.h"
#include "IconCache.h"
#include "Config.h"
#include "ConfigJSON.h"
#include "KeybindHUD.h"
#include "Unload.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cmath>

namespace Menu {
    namespace UIRender {

        using namespace Style;
        using namespace W;

        // ═══════════════════════════════════════════════════════════════
        //  STATE
        // ═══════════════════════════════════════════════════════════════
        inline bool& GetUnloadFlag() { static bool v = false; return v; }
        static constexpr float DRAG_STRIP_HEIGHT = 12.f;

        // ═══════════════════════════════════════════════════════════════
        //  LABELS
        // ═══════════════════════════════════════════════════════════════
        inline const char* PageLabel(int page) {
            // Single source of truth: MenuNav owns labels, icons and subtitles.
            return Nav::PageLabel(page);
        }

        inline const char* CategoryLabel(int cat) {
            return Nav::CategoryLabel(cat);
        }

        inline const char* CategoryHint(int cat) {
            switch (cat) {
            case Nav::CAT_HOME:    return Lang::T("cat.home.hint");
            case Nav::CAT_AIMBOT:  return Lang::T("cat.aimbot.hint");
            case Nav::CAT_VISUALS: return Lang::T("cat.visuals.hint");
            case Nav::CAT_MISC:    return Lang::T("cat.misc.hint");
            case Nav::CAT_HUD:     return Lang::T("cat.hud.hint");
            case Nav::CAT_AI:      return Lang::T("cat.ai.hint");
            case Nav::CAT_CONFIG:  return Lang::T("cat.config.hint");
            case Nav::CAT_EXTRA:   return Lang::T("cat.extra.hint");
            default:               return Lang::T("cat.default.hint");
            }
        }

        // ═══════════════════════════════════════════════════════════════
        //  BACKDROP — obsidian mesh + aurora fields + grain
        // ═══════════════════════════════════════════════════════════════
        static inline void DrawBackdrop(ImDrawList* dl, ImVec2 wp, ImVec2 wMax,
            float t)
        {
            const float w = wMax.x - wp.x;
            const float h = wMax.y - wp.y;
            if (w <= 1.f || h <= 1.f) return;

            ImU32 accent = Col::Accent();
            float aurora = UI::auroraIntensity;
            float grain = UI::grainIntensity;
            float vignette = UI::vignetteIntensity;

            // Runtime radius: the Appearance page can change the shell round.
            const float R = Anim::Clamp(g_radiusWindow, 0.f, 28.f);

            SoftShadow(dl, wp, wMax, R, 1.25f, 16);

            // base — slight tone shift per background style
            float base[4] = { SURFACE_BG[0], SURFACE_BG[1], SURFACE_BG[2], SURFACE_BG[3] };
            switch (UI::backgroundStyle) {
            case 1: base[0] += 0.012f; base[1] += 0.010f; base[2] += 0.008f; break;
            case 2: base[2] += 0.020f; base[0] += 0.004f; break;
            case 3: base[0] -= 0.006f; base[1] -= 0.004f; base[2] -= 0.002f; break;
            default: break;
            }
            dl->AddRectFilled(wp, wMax, Col::F4(base), R);

            dl->PushClipRect(wp, wMax, true);

            // top sheen — inset horizontally so it stays inside the rounded shape
            dl->AddRectFilledMultiColor(
                ImVec2(wp.x + R, wp.y),
                ImVec2(wMax.x - R, wp.y + h * 0.42f),
                IM_COL32(255, 255, 255, 8), IM_COL32(255, 255, 255, 8),
                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));

            // Soft accent washes. AddRectFilledMultiColor() cannot round its
            // own corners, so every wash is inset by the window radius: the
            // glow can then never bleed into the four corner squares and the
            // shell keeps a perfectly even silhouette.
            if (aurora > 0.01f) {
                float pulse = 0.75f + 0.25f * sinf(t * 0.37f);
                dl->AddRectFilledMultiColor(
                    ImVec2(wp.x + R, wp.y + R),
                    ImVec2(wp.x + w * 0.64f, wp.y + h * 0.58f),
                    Col::A(accent, (int)(12.f * aurora * pulse)),
                    Col::A(accent, (int)(4.f * aurora * pulse)),
                    IM_COL32(255, 255, 255, 0),
                    Col::A(accent, (int)(3.f * aurora * pulse)));
                dl->AddRectFilledMultiColor(
                    ImVec2(wp.x + w * 0.38f, wp.y + h * 0.48f),
                    ImVec2(wMax.x - R, wMax.y - R),
                    IM_COL32(255, 255, 255, 0),
                    Col::A(IM_COL32(90, 150, 255, 255), (int)(3.f * aurora)),
                    Col::A(IM_COL32(110, 140, 255, 255), (int)(7.f * aurora)),
                    IM_COL32(255, 255, 255, 0));
            }

            // optional grid — kept off the corner squares
            if (UI::backgroundGrid) {
                ImU32 gcol = Col::A(IM_COL32(255, 255, 255, 255), 6);
                for (float x = wp.x + R + 40.f; x < wMax.x - R; x += 40.f)
                    dl->AddLine(ImVec2(x, wp.y + R), ImVec2(x, wMax.y - R), gcol, 1.f);
                for (float y = wp.y + R + 40.f; y < wMax.y - R; y += 40.f)
                    dl->AddLine(ImVec2(wp.x + R, y), ImVec2(wMax.x - R, y), gcol, 1.f);
            }

            // grain — deterministic dots, cheap and stable
            if (grain > 0.01f) {
                float gw = w - R * 2.f;
                float gh = h - R * 2.f;
                int n = (int)(gw * gh / 2600.f);
                if (n > 420) n = 420;
                for (int i = 0; i < n; ++i) {
                    float rx = Anim::Hash01((unsigned)(i * 2654435761u));
                    float ry = Anim::Hash01((unsigned)(i * 40503u + 17u));
                    float a = Anim::Hash01((unsigned)(i * 97u + 7u));
                    dl->AddRectFilled(
                        ImVec2(wp.x + R + rx * gw, wp.y + R + ry * gh),
                        ImVec2(wp.x + R + rx * gw + 1.f, wp.y + R + ry * gh + 1.f),
                        IM_COL32(255, 255, 255, (int)(a * 10.f * grain)));
                }
            }

            // bottom vignette
            dl->AddRectFilledMultiColor(
                ImVec2(wp.x + R, wp.y + h * 0.58f),
                ImVec2(wMax.x - R, wMax.y),
                IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0),
                IM_COL32(0, 0, 0, (int)(42.f * vignette)),
                IM_COL32(0, 0, 0, (int)(42.f * vignette)));

            dl->PopClipRect();

            // rims
            dl->AddRect(wp, wMax, Col::A(accent, (int)(30.f * UI::glowIntensity)),
                R, 0, 1.f);
            dl->AddRect(ImVec2(wp.x + 1.f, wp.y + 1.f),
                ImVec2(wMax.x - 1.f, wMax.y - 1.f),
                Col::A(IM_COL32(255, 255, 255, 255), 10),
                R > 1.f ? R - 1.f : 0.f, 0, 1.f);
        }

        // ═══════════════════════════════════════════════════════════════
        //  WINDOW DRAG
        // ═══════════════════════════════════════════════════════════════
        static inline void ApplyWindowDrag(float width)
        {
            if (UI::windowLocked || UI::windowPinned) return;
            if (!ImGui::IsItemActive() ||
                !ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.f))
                return;

            ImGuiIO& io = ImGui::GetIO();
            ImVec2 pos = ImGui::GetWindowPos();
            pos.x += io.MouseDelta.x;
            pos.y += io.MouseDelta.y;
            pos.x = Anim::Clamp(pos.x, -width + 160.f, io.DisplaySize.x - 160.f);
            pos.y = Anim::Clamp(pos.y, 0.f, io.DisplaySize.y - 48.f);
            ImGui::SetWindowPos(pos);
        }

        static inline void ToggleWindowSize()
        {
            ImVec2 cur = ImGui::GetWindowSize();
            ImVec2 ds = ImGui::GetIO().DisplaySize;
            bool big = cur.x > WINDOW_W_DEFAULT + 40.f;

            ImVec2 target;
            if (big) target = ImVec2(WINDOW_W_DEFAULT, WINDOW_H_DEFAULT);
            else {
                target.x = ImMax(WINDOW_W_DEFAULT, ImMin(ds.x - 24.f, 1200.f));
                target.y = ImMax(WINDOW_H_DEFAULT, ImMin(ds.y - 24.f, 760.f));
            }
            ImGui::SetWindowSize(target);
        }

        static inline void DragStrip(float width)
        {
            const float H = DRAG_STRIP_HEIGHT;
            ImVec2 start = ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton("##tb_drag_fallback", ImVec2(width, H));
            bool hov = ImGui::IsItemHovered();
            if (hov && !UI::windowPinned) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            ApplyWindowDrag(width);
            if (hov && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                ToggleWindowSize();

            ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + H));

            ImDrawList* dl = ImGui::GetWindowDrawList();
            float cx = start.x + width * 0.5f;
            float cy = start.y + H * 0.5f;
            for (int i = -1; i <= 1; ++i)
                dl->AddCircleFilled(ImVec2(cx + i * 5.f, cy), 1.1f,
                    Col::A(IM_COL32(255, 255, 255, 255), 55), 8);

            // Commit the cursor move (see ImGui 1.92 boundary assert).
            ImGui::Dummy(ImVec2(0.f, 0.f));
        }

        // ═══════════════════════════════════════════════════════════════
        //  TITLEBAR — brand, breadcrumb, status, controls, live logo slot
        // ═══════════════════════════════════════════════════════════════
        static inline void TitleBar(float width, bool* open, float t)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            const float H = TITLEBAR_HEIGHT;
            ImVec2 p1(p.x + width, p.y + H);
            ImU32 accent = Col::Accent();
            const float R = Anim::Clamp(g_radiusWindow, 0.f, 28.f);

            // surface
            dl->AddRectFilled(p, p1, Col::F4(SURFACE_TITLEBAR),
                R, ImDrawFlags_RoundCornersTop);
            dl->AddRectFilledMultiColor(
                ImVec2(p.x + R, p.y),
                ImVec2(p1.x - R, p.y + H * 0.72f),
                IM_COL32(255, 255, 255, 7), IM_COL32(255, 255, 255, 4),
                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));

            // accent hairline on the top edge
            dl->AddRectFilledMultiColor(
                ImVec2(p.x + R, p.y + 1.f),
                ImVec2(p1.x - R, p.y + 2.f),
                Col::A(accent, 10), Col::A(accent, 160),
                Col::A(accent, 160), Col::A(accent, 10));
            dl->AddLine(ImVec2(p.x, p.y + H), ImVec2(p1.x, p.y + H),
                Col::F4(BORDER_DEFAULT), 1.f);

            const float cy = p.y + H * 0.5f;

            // ── brand mark (logo.ico; also the splash landing target)
            const float LOGO = 28.f;
            ImVec2 lp(p.x + 12.f, cy - LOGO * 0.5f);
            ImU32 markTop = Col::A(accent, 240);
            ImU32 markBot = Col::A(Col::Accent2(), 235);
            // Solid rounded tile + inset highlight
            dl->AddRectFilled(lp, ImVec2(lp.x + LOGO, lp.y + LOGO),
                Anim::MixCol(markTop, markBot, 0.55f), 9.f);
            dl->AddRectFilledMultiColor(
                ImVec2(lp.x + 9.f, lp.y + 1.f),
                ImVec2(lp.x + LOGO - 9.f, lp.y + LOGO * 0.52f),
                Col::A(IM_COL32(255, 255, 255, 255), 46),
                Col::A(IM_COL32(255, 255, 255, 255), 20),
                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));
            dl->AddRect(lp, ImVec2(lp.x + LOGO, lp.y + LOGO),
                Col::A(IM_COL32(255, 255, 255, 255), 40), 9.f, 0, 1.f);

            // Draw logo.ico instead of procedural crosshair
            ImTextureID logoTex = ::IconCache::Get("logo", (int)LOGO);
            if (logoTex) {
                dl->AddImageRounded(logoTex, lp, ImVec2(lp.x + LOGO, lp.y + LOGO),
                    ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, 9.f);
            }

            Menu::g_logoScreenPos = lp;
            Menu::g_logoSize = LOGO;
            Menu::g_logoValid = true;

            // ── brand
            float bx = lp.x + LOGO + 11.f;
            Text(F_Title(), FS_Header(), ImVec2(bx, p.y + 9.f),
                Col::F4(TEXT_PRIMARY), "KROSHIK");
            float brandW = CalcText(F_Title(), FS_Header(), "KROSHIK").x;

            {
                ImVec2 vp(bx + brandW + 7.f, p.y + 11.f);
                dl->AddRectFilled(vp, ImVec2(vp.x + 27.f, vp.y + 14.f),
                    Col::A(accent, 28), 4.f);
                dl->AddRect(vp, ImVec2(vp.x + 27.f, vp.y + 14.f),
                    Col::A(accent, 90), 4.f, 0, 1.f);
                Text(F_Semi(), 10.f, ImVec2(vp.x + 6.f, vp.y + 2.5f),
                    Col::A(accent, 245), "V7");
            }
            Text(F_Medium(), FS_Small(), ImVec2(bx, p.y + 27.f),
                Col::F4(TEXT_MUTED), Lang::T("brand.tagline"));

            // ── right-hand controls
            const float BTN = 27.f;
            const float GAP = 4.f;
            float right = p.x + width - 10.f;
            float closeX = right - BTN;
            float searchX = closeX - BTN - GAP;
            float pinX = searchX - BTN - GAP;
            float setX = pinX - BTN - GAP;

            // status pill
            float statusLeft = setX;
            bool showStatus = UI::showStatus && width > 720.f;
            if (showStatus) {
                const char* st = Lang::T("status.ready");
                float stw = CalcText(F_Semi(), 10.f, st).x + 22.f;
                ImVec2 sp(setX - GAP - 8.f - stw, cy - 8.5f);
                dl->AddRectFilled(sp, ImVec2(sp.x + stw, sp.y + 17.f),
                    Col::A(IM_COL32(255, 255, 255, 255), 6), 5.f);
                float pulse = 0.55f + 0.45f * sinf(t * 2.2f);
                dl->AddCircleFilled(ImVec2(sp.x + 9.f, sp.y + 8.5f), 2.6f,
                    Col::A(Col::F4(COLOR_SUCCESS), (int)(190.f + 65.f * pulse)), 10);
                Text(F_Semi(), 10.f, ImVec2(sp.x + 15.f, sp.y + 4.f),
                    Col::F4(TEXT_SECONDARY), st);
                statusLeft = sp.x;
            }

            // breadcrumb
            float bcLeft = bx + brandW + 60.f;
            float bcRight = statusLeft - 16.f;
            if (UI::showBreadcrumb && width > 760.f && bcRight - bcLeft > 120.f) {
                const char* cat = CategoryLabel(Nav::GetCategory());
                const char* page = PageLabel(Nav::GetPage());
                float catW = CalcText(F_Medium(), FS_Small(), cat).x;
                float pageW = CalcText(F_Semi(), FS_Body(), page).x;
                float total = catW + 20.f + pageW;
                float x = bcLeft;
                if (x + total > bcRight) x = bcRight - total;
                if (x >= bcLeft - 1.f) {
                    Text(F_Medium(), FS_Small(), ImVec2(x, cy - 5.f),
                        Col::F4(TEXT_MUTED), cat);
                    Icons::IconDrawCenter("chevron-right", x + catW + 9.f,
                        cy, 9.f, Col::A(accent, 150));
                    Text(F_Semi(), FS_Body(), ImVec2(x + catW + 20.f, cy - 6.f),
                        Col::F4(TEXT_PRIMARY), page);
                }
            }

            // drag region
            float dragX = p.x + 6.f;
            float dragW = bcRight - dragX - 8.f;
            if (dragW > 40.f) {
                ImGui::SetCursorScreenPos(ImVec2(dragX, p.y + 4.f));
                ImGui::InvisibleButton("##tb_drag", ImVec2(dragW, H - 8.f));
                bool hov = ImGui::IsItemHovered();
                if (hov && !UI::windowPinned) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                ApplyWindowDrag(width);
                if (hov && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                    ToggleWindowSize();
            }

            // buttons
            ImGui::SetCursorScreenPos(ImVec2(setX, cy - BTN * 0.5f));
            if (IconBtn("tb_settings", "settings-2", BTN, "page.appearance")) {
                Nav::SetCategory(Nav::CAT_EXTRA);
                Nav::SetPage(Nav::PAGE_APPEARANCE);
            }

            ImGui::SetCursorScreenPos(ImVec2(pinX, cy - BTN * 0.5f));
            if (IconBtn("tb_pin", UI::windowPinned ? "pin" : "pin-off", BTN,
                UI::windowPinned ? "tooltip.unpin_window" : "tooltip.pin_window"))
                UI::windowPinned = !UI::windowPinned;

            ImGui::SetCursorScreenPos(ImVec2(searchX, cy - BTN * 0.5f));
            if (IconBtn("tb_search", "search", BTN, "sidebar.search_tip"))
                Search::Toggle();

            ImGui::SetCursorScreenPos(ImVec2(closeX, cy - BTN * 0.5f));
            if (IconBtn("tb_close", "x", BTN, "btn.close", true) && open)
                *open = false;

            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y));
            ImGui::Dummy(ImVec2(width, H));
        }

        // ═══════════════════════════════════════════════════════════════
        //  PAGE HEADING
        // ═══════════════════════════════════════════════════════════════
        static inline void PageHeading(float width)
        {
            if (UI::pageHeadingStyle == 2) return;

            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            int page = Nav::GetPage();
            int cat = Nav::GetCategory();
            bool compact = UI::compactMode || UI::pageHeadingStyle == 1;
            float H = compact ? 40.f : 62.f;
            ImVec2 p1(p.x + width, p.y + H);
            ImU32 accent = Col::Accent();
            const float HR = Anim::Clamp(g_radiusCard, 0.f, 24.f);

            dl->AddRectFilled(p, p1, Col::F4(SURFACE_PANEL, 0.55f), HR);
            dl->AddRectFilledMultiColor(
                ImVec2(p.x + HR, p.y),
                ImVec2(p1.x - HR, p.y + H * 0.8f),
                Col::A(accent, 12), Col::A(accent, 3),
                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));
            dl->AddRect(p, p1, Col::F4(BORDER_DEFAULT), HR, 0, 1.f);
            dl->AddRectFilled(ImVec2(p.x + 1.f, p.y + 10.f),
                ImVec2(p.x + 4.f, p1.y - 10.f), Col::A(accent, 225), 2.f);

            // icon tile
            float tx = p.x + 15.f;
            if (!compact) {
                ImVec2 ip(p.x + 14.f, p.y + 16.f);
                dl->AddRectFilled(ip, ImVec2(ip.x + 30.f, ip.y + 30.f),
                    Col::A(accent, 24), 8.f);
                Icons::IconDrawCenter(Nav::PageIcon(page), ip.x + 15.f, ip.y + 15.f,
                    16.f, Col::A(accent, 245));
                tx = ip.x + 40.f;
            }

            Text(F_Title(), compact ? FS_Header() : FS_Title(),
                ImVec2(tx, p.y + (compact ? 10.f : 7.f)),
                Col::F4(TEXT_PRIMARY), PageLabel(page));

            if (!compact) {
                Text(F_Medium(), FS_Small(), ImVec2(tx, p.y + 31.f),
                    Col::F4(TEXT_MUTED), CategoryHint(cat));
            }

            // right chips
            {
                float rx = p1.x - 12.f;
                float cy = p.y + (H - 17.f) * 0.5f;

                // pin button
                ImGui::SetCursorScreenPos(ImVec2(rx - 18.f, cy - 2.f));
                if (IconBtn("ph_pin", Nav::IsPinned(page) ? "pin" : "pin-off",
                    18.f, Nav::IsPinned(page) ? "tooltip.unpin_page" : "tooltip.pin_page"))
                    Nav::TogglePin(page);
                rx -= 26.f;

                char catUp[48];
                const char* catName = CategoryLabel(cat);
                size_t n = strlen(catName);
                if (n > 47) n = 47;
                for (size_t i = 0; i < n; ++i)
                    catUp[i] = (char)toupper((unsigned char)catName[i]);
                catUp[n] = 0;

                float cw = CalcText(F_Semi(), 10.f, catUp).x + 16.f;
                ImVec2 cp(rx - cw, cy);
                dl->AddRectFilled(cp, ImVec2(cp.x + cw, cp.y + 17.f),
                    Col::A(accent, 26), 4.f);
                dl->AddRect(cp, ImVec2(cp.x + cw, cp.y + 17.f),
                    Col::A(accent, 80), 4.f, 0, 1.f);
                Text(F_Semi(), 10.f, ImVec2(cp.x + 8.f, cp.y + 4.f),
                    Col::A(accent, 240), catUp);
                rx = cp.x - 6.f;

                if (UI::showPageBadges && Nav::PageHasPreview(page)) {
                    const char* tag = Lang::T("badge.preview");
                    float pw = CalcText(F_Semi(), 10.f, tag).x + 16.f;
                    ImVec2 pp(rx - pw, cy);
                    dl->AddRectFilled(pp, ImVec2(pp.x + pw, pp.y + 17.f),
                        IM_COL32(255, 255, 255, 7), 4.f);
                    Text(F_Semi(), 10.f, ImVec2(pp.x + 8.f, pp.y + 4.f),
                        Col::F4(TEXT_SECONDARY), tag);
                }
            }

            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y));
            ImGui::Dummy(ImVec2(width, H + 8.f));
        }

        // ═══════════════════════════════════════════════════════════════
        //  FOOTER
        // ═══════════════════════════════════════════════════════════════
        static inline void Footer(float width)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            const float H = FOOTER_HEIGHT;
            ImVec2 p1(p.x + width, p.y + H);
            ImU32 accent = Col::Accent();
            const float R = Anim::Clamp(g_radiusWindow, 0.f, 28.f);

            dl->AddLine(ImVec2(p.x, p.y), ImVec2(p1.x, p.y),
                Col::F4(BORDER_DEFAULT), 1.f);
            dl->AddRectFilledMultiColor(
                ImVec2(p.x + R, p.y),
                ImVec2(p1.x - R, p1.y),
                IM_COL32(255, 255, 255, 4), IM_COL32(255, 255, 255, 4),
                IM_COL32(0, 0, 0, 10), IM_COL32(0, 0, 0, 10));

            ImGui::SetCursorScreenPos(ImVec2(p.x + 12.f, p.y + 5.f));
            Perf::Render();
            float afterPerf = ImGui::GetItemRectMax().x;

            {
                float x = afterPerf + 12.f;
                float cy = p.y + H * 0.5f;
                dl->AddCircleFilled(ImVec2(x + 3.f, cy), 2.4f,
                    Col::A(Col::F4(COLOR_SUCCESS), 220), 10);
                Text(F_Semi(), 10.f, ImVec2(x + 10.f, cy - 4.5f),
                    Col::F4(TEXT_MUTED), Lang::T("footer.local"));
            }

            // The palette shortcut now lives in the sidebar search row and in
            // the Home session card, so the footer stays calm: status on the
            // left, build number and settings on the right.
            float gearX = p1.x - 10.f - 18.f;
            ImGui::SetCursorScreenPos(ImVec2(gearX, p.y + (H - 18.f) * 0.5f));
            if (IconBtn("ft_settings", "settings-2", 18.f, "page.appearance")) {
                Nav::SetCategory(Nav::CAT_EXTRA);
                Nav::SetPage(Nav::PAGE_APPEARANCE);
            }

            TextRight(F_Semi(), 10.f, gearX - 9.f, p.y + (H - 10.f) * 0.5f,
                Col::A(accent, 185), Lang::T("footer.version"));

            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y));
            ImGui::Dummy(ImVec2(width, H));
        }

        // ═══════════════════════════════════════════════════════════════
        //  PROFILE POPUP
        // ═══════════════════════════════════════════════════════════════
        static inline bool ProfileRow(ImDrawList* dl, const char* id,
            const char* icon, const char* label, ImU32 col, float width)
        {
            ImGui::PushID(id);
            ImVec2 p = ImGui::GetCursorScreenPos();
            const float H = 24.f;
            ImGui::InvisibleButton("##row", ImVec2(width, H));
            bool hov = ImGui::IsItemHovered();
            bool clk = ImGui::IsItemClicked();
            float hv = Anim::HoverAnim(ImGui::GetID("##row"), hov);
            ImGui::PopID();

            if (hv > 0.01f) {
                dl->AddRectFilled(p, ImVec2(p.x + width, p.y + H),
                    IM_COL32(255, 255, 255, (int)(hv * 11.f)), 5.f);
            }
            Icons::IconDrawCenter(icon, p.x + 11.f, p.y + H * 0.5f, 13.f, col);
            Text(F_Body(), FS_Body(),
                ImVec2(p.x + 27.f, p.y + (H - FS_Body()) * 0.5f), col, label);
            return clk;
        }

        static inline void ProfilePopup()
        {
            static char nameBuf[32] = "";
            static bool nameSync = true;

            if (Menu::User::ShowProfileMenu) {
                nameSync = true;
                ImGui::OpenPopup("##profile");
                Menu::User::ShowProfileMenu = false;
            }

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 14));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, RADIUS_POPUP);
            ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.f);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 5));
            ImGui::PushStyleColor(ImGuiCol_PopupBg, Col::V4(SURFACE_TOOLTIP));
            ImGui::PushStyleColor(ImGuiCol_Border, Col::V4(BORDER_HOVER));
            ImGui::PushStyleColor(ImGuiCol_Text, Col::V4(TEXT_PRIMARY));
            ImGui::PushStyleColor(ImGuiCol_TextDisabled, Col::V4(TEXT_MUTED));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, Col::V4(SURFACE_INPUT));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Col::V4(SURFACE_INPUT_HOVER));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Col::V4(SURFACE_INPUT_HOVER));
            ImGui::PushStyleColor(ImGuiCol_Separator, Col::V4(BORDER_DEFAULT));

            if (ImGui::BeginPopup("##profile")) {
                ImDrawList* dl = ImGui::GetWindowDrawList();
                const float WIDTH = 228.f;
                ImVec2 p = ImGui::GetCursorScreenPos();
                const float AV = 42.f;

                if (Menu::User::Avatar) {
                    dl->AddImageRounded(Menu::User::Avatar, p,
                        ImVec2(p.x + AV, p.y + AV), ImVec2(0, 0), ImVec2(1, 1),
                        IM_COL32_WHITE, 9.f);
                }
                else {
                    dl->AddRectFilled(p, ImVec2(p.x + AV, p.y + AV),
                        Col::A(Col::Accent(), 235), 9.f);
                    char ini[2] = { Menu::User::Name[0], 0 };
                    ImVec2 ts = CalcText(F_Semi(), 17.f, ini);
                    Text(F_Semi(), 17.f,
                        ImVec2(p.x + (AV - ts.x) * 0.5f, p.y + (AV - ts.y) * 0.5f),
                        IM_COL32(22, 18, 15, 255), ini);
                }
                dl->AddRect(p, ImVec2(p.x + AV, p.y + AV),
                    Col::A(Col::Accent(), 120), 9.f, 0, 1.f);

                float nx = p.x + AV + 11.f;
                Text(F_Semi(), FS_Body(), ImVec2(nx, p.y + 5.f),
                    Col::F4(TEXT_PRIMARY), Menu::User::Name);
                {
                    ImVec2 ps = CalcText(F_Semi(), 10.f, Menu::User::Plan);
                    float bw = ps.x + 14.f;
                    ImVec2 bp(nx, p.y + 23.f);
                    dl->AddRectFilled(bp, ImVec2(bp.x + bw, bp.y + 15.f),
                        Col::A(Col::Accent(), 28), 4.f);
                    dl->AddRect(bp, ImVec2(bp.x + bw, bp.y + 15.f),
                        Col::A(Col::Accent(), 85), 4.f, 0, 1.f);
                    Text(F_Semi(), 10.f, ImVec2(bp.x + 7.f, bp.y + 3.f),
                        Col::A(Col::Accent(), 245), Menu::User::Plan);
                }

                ImGui::Dummy(ImVec2(WIDTH, AV));
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if (nameSync) {
                    snprintf(nameBuf, sizeof(nameBuf), "%s", Menu::User::Name);
                    nameSync = false;
                }
                Text(F_Semi(), 10.f, ImGui::GetCursorScreenPos(),
                    Col::F4(TEXT_MUTED), Lang::T("label.nickname"));
                ImGui::Spacing();
                ImGui::SetNextItemWidth(WIDTH);
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(9, 6));
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, RADIUS_INPUT);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
                bool enter = ImGui::InputText("##nick", nameBuf, sizeof(nameBuf),
                    ImGuiInputTextFlags_EnterReturnsTrue);
                ImGui::PopStyleVar(3);
                if (enter || ImGui::IsItemDeactivatedAfterEdit()) {
                    snprintf(Menu::User::Name, sizeof(Menu::User::Name), "%s",
                        nameBuf);
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if (ProfileRow(dl, "p_look", "palette", Lang::T("page.appearance"),
                    Col::F4(TEXT_SECONDARY), WIDTH)) {
                    Nav::SetCategory(Nav::CAT_EXTRA);
                    Nav::SetPage(Nav::PAGE_APPEARANCE);
                    ImGui::CloseCurrentPopup();
                }
                if (ProfileRow(dl, "p_prof", "folder", Lang::T("page.profiles"),
                    Col::F4(TEXT_SECONDARY), WIDTH)) {
                    Nav::SetCategory(Nav::CAT_CONFIG);
                    Nav::SetPage(Nav::PAGE_PROFILES);
                    ImGui::CloseCurrentPopup();
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if (ProfileRow(dl, "p_unload", "power", Lang::T("btn.unload"),
                    Col::F4(COLOR_DANGER), WIDTH)) {
                    GetUnloadFlag() = true;
                    ImGui::CloseCurrentPopup();
                }

                ImGui::EndPopup();
            }
            ImGui::PopStyleColor(8);
            ImGui::PopStyleVar(4);
        }

        // ═══════════════════════════════════════════════════════════════
        //  UNLOAD MODAL
        // ═══════════════════════════════════════════════════════════════
        static inline void UnloadModal()
        {
            if (GetUnloadFlag()) {
                ImGui::OpenPopup("##unload");
                GetUnloadFlag() = false;
            }

            ImVec2 c = ImGui::GetIO().DisplaySize;
            c.x *= 0.5f; c.y *= 0.5f;
            ImGui::SetNextWindowPos(c, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, RADIUS_POPUP);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 18));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, Col::V4(SURFACE_TOOLTIP));
            ImGui::PushStyleColor(ImGuiCol_Border, Col::V4(BORDER_HOVER));
            ImGui::PushStyleColor(ImGuiCol_Text, Col::V4(TEXT_PRIMARY));

            if (ImGui::BeginPopupModal("##unload", nullptr,
                ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar))
            {
                ImDrawList* dl = ImGui::GetWindowDrawList();
                ImVec2 p = ImGui::GetCursorScreenPos();

                ImVec2 tp(p.x, p.y);
                dl->AddRectFilled(tp, ImVec2(tp.x + 30.f, tp.y + 30.f),
                    Col::A(Col::F4(COLOR_WARNING), 26), 8.f);
                dl->AddRect(tp, ImVec2(tp.x + 30.f, tp.y + 30.f),
                    Col::A(Col::F4(COLOR_WARNING), 90), 8.f, 0, 1.f);
                Icons::IconDrawCenter("triangle-alert", tp.x + 15.f, tp.y + 15.f,
                    16.f, Col::F4(COLOR_WARNING));

                Text(F_Title(), FS_Header(), ImVec2(tp.x + 40.f, tp.y + 1.f),
                    Col::F4(TEXT_PRIMARY), Lang::T("unload.title"));
                Text(F_Body(), FS_Small(), ImVec2(tp.x + 40.f, tp.y + 18.f),
                    Col::F4(TEXT_MUTED), Lang::T("unload.sub"));
                ImGui::Dummy(ImVec2(320.f, 38.f));

                {
                    ImVec2 bp = ImGui::GetCursorScreenPos();
                    Text(F_Body(), FS_Small(), bp, Col::F4(TEXT_SECONDARY),
                        Lang::T("unload.body1"));
                    Text(F_Body(), FS_Small(), ImVec2(bp.x, bp.y + 13.f),
                        Col::F4(TEXT_SECONDARY), Lang::T("unload.body2"));
                    ImGui::Dummy(ImVec2(320.f, 30.f));
                }

                if (Btn(Lang::T("btn.confirm"), ImVec2(150, 28), BTN_DANGER)) {
                    Config::OnExit();
                    Unload::Unload();
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine(0, 10.f);
                if (Btn(Lang::T("btn.cancel"), ImVec2(150, 28), BTN_SECONDARY))
                    ImGui::CloseCurrentPopup();

                ImGui::EndPopup();
            }
            ImGui::PopStyleColor(3);
            ImGui::PopStyleVar(3);
        }

        // ═══════════════════════════════════════════════════════════════
        //  SEARCH SCRIM
        // ═══════════════════════════════════════════════════════════════
        static inline void SearchScrimOverlay(ImVec2 pos, ImVec2 size)
        {
            if (Search::GetAnim() <= 0.001f) return;

            ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
            ImGui::SetNextWindowSize(size, ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.f);

            ImGuiWindowFlags f =
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground |
                ImGuiWindowFlags_NoFocusOnAppearing |
                ImGuiWindowFlags_NoBringToFrontOnFocus;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));

            ImGui::Begin("##KroshikScrim", nullptr, f);
            Search::DrawScrim(ImGui::GetWindowDrawList(), pos, size);
            ImGui::End();

            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(3);
        }

        // ═══════════════════════════════════════════════════════════════
        //  BODY
        // ═══════════════════════════════════════════════════════════════
        inline void Body(bool* open, float dt)
        {
            ImGuiIO& io = ImGui::GetIO();
            bool isOpen = (open && *open);

            if (!isOpen && Search::IsOpen()) Search::Close();
            Search::Tick();

            if (isOpen && !io.WantTextInput) {
                if ((ImGui::IsKeyPressed(ImGuiKey_F, false) ||
                    ImGui::IsKeyPressed(ImGuiKey_K, false)) &&
                    (io.KeyCtrl || io.KeySuper))
                    Search::Toggle();
            }

            float target = isOpen ? 1.f : 0.f;
            if (UI::animatedOpen && !UI::reduceMotion)
                Menu::g_openAnim = Anim::Damp(Menu::g_openAnim, target,
                    Anim::Speed(), dt);
            else
                Menu::g_openAnim = target;

            if (Menu::g_openAnim < 0.004f) Menu::g_openAnim = 0.f;
            if (Menu::g_openAnim > 0.996f) Menu::g_openAnim = 1.f;

            float alpha = Menu::g_openAnim;
            if (alpha <= 0.001f) {
                Anim::g_alpha = 1.f;
                return;
            }

            Anim::g_alpha = alpha;

            float maxW = io.DisplaySize.x - 12.f;
            float maxH = io.DisplaySize.y - 12.f;
            if (maxW < WINDOW_W_MIN) maxW = WINDOW_W_MIN;
            if (maxH < WINDOW_H_MIN) maxH = WINDOW_H_MIN;

            float useW = WINDOW_W_DEFAULT;
            float useH = WINDOW_H_DEFAULT;
            if (useW > maxW) useW = maxW;
            if (useH > maxH) useH = maxH;

            ImGui::SetNextWindowSize(ImVec2(useW, useH), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowPos(
                ImVec2((io.DisplaySize.x - useW) * 0.5f,
                    (io.DisplaySize.y - useH) * 0.5f),
                ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSizeConstraints(
                ImVec2(WINDOW_W_MIN, WINDOW_H_MIN), ImVec2(maxW, maxH));

            ImGuiWindowFlags flags =
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground |
                ImGuiWindowFlags_NoMove;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(5, 4));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

            ImVec2 shellPos(0, 0), shellSize(0, 0);
            ImGui::Begin("##KroshikObsidian", open, flags);
            {
                ImVec2 wp = ImGui::GetWindowPos();
                ImVec2 ws = ImGui::GetWindowSize();
                shellPos = wp;
                shellSize = ws;
                Layout::windowW = ws.x;
                Layout::windowH = ws.y;
                ImDrawList* dl = ImGui::GetWindowDrawList();
                ImVec2 wMax(wp.x + ws.x, wp.y + ws.y);
                float t = Anim::g_kit.time;

                DrawBackdrop(dl, wp, wMax, t);

                float headerH = UI::showHeader ? TITLEBAR_HEIGHT
                    : DRAG_STRIP_HEIGHT;
                if (UI::showHeader) TitleBar(ws.x, open, t);
                else DragStrip(ws.x);

                float footerH = UI::showFooter ? FOOTER_HEIGHT : 0.f;
                float bodyTop = wp.y + headerH;
                float footerTop = wp.y + ws.y - footerH;
                float bodyH = footerTop - bodyTop;
                if (bodyH < 60.f) bodyH = 60.f;

                ImGui::SetCursorScreenPos(ImVec2(wp.x, bodyTop));
                ImGui::BeginChild("##MainBody", ImVec2(0, bodyH),
                    ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar);
                {
                    float availW = ImGui::GetContentRegionAvail().x;
                    bool previewPage = Nav::PageHasPreview(Nav::GetPage());
                    float previewW = UI::previewWidth > 120.f
                        ? UI::previewWidth : PREVIEW_WIDTH;
                    bool hasPreview = UI::showPreview && previewPage &&
                        !UI::compactMode && ws.x >= 860.f &&
                        availW > previewW + 380.f;

                    float contentW = hasPreview ? availW - previewW - 10.f : 0.f;

                    float pad = UI::compactMode ? 10.f : PAD_CONTENT;
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                        ImVec2(pad, pad));
                    ImGui::BeginChild("##Content", ImVec2(contentW, 0),
                        ImGuiChildFlags_None, ImGuiWindowFlags_None);
                    {
                        PageHeading(ImGui::GetContentRegionAvail().x);
                        ImGui::Dummy(ImVec2(0, 1.f));

                        Nav::TickPageAnim(dt);
                        float pA = Anim::Ease::OutCubic(
                            Anim::Clamp01(Nav::GetPageAnim()));
                        int dir = Nav::GetTransitionDir();
                        bool resetScroll = Nav::ConsumeScrollReset();

                        float prevAlpha = Anim::g_alpha;
                        Anim::g_alpha = alpha * pA;
                        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha * pA);

                        ImGui::BeginChild("##Scroll", ImVec2(0, 0),
                            ImGuiChildFlags_None,
                            ImGuiWindowFlags_AlwaysVerticalScrollbar);
                        {
                            if (resetScroll) ImGui::SetScrollY(0.f);

                            float slide = UI::reduceMotion ? 0.f
                                : (1.f - pA) * 14.f * (float)(dir >= 0 ? 1 : -1);
                            if (slide != 0.f)
                                ImGui::SetCursorPosY(ImGui::GetCursorPosY() + slide);

                            Pages::Draw();
                            // Safety net: never let a page end on a bare
                            // SetCursorPos()/SetCursorScreenPos() call — ImGui
                            // 1.92 asserts at EndChild() in that case.
                            ImGui::Dummy(ImVec2(0.f, 0.f));
                        }
                        ImGui::EndChild();

                        ImGui::PopStyleVar();
                        Anim::g_alpha = prevAlpha;
                    }
                    ImGui::EndChild();
                    ImGui::PopStyleVar();

                    if (hasPreview) {
                        ImGui::SameLine(0, 10.f);
                        ImVec2 pv = ImGui::GetCursorScreenPos();
                        ImGui::SetCursorScreenPos(ImVec2(pv.x, pv.y + pad));
                        Preview::Render(previewW, bodyH - pad * 2.f);
                    }
                }
                ImGui::EndChild();

                if (UI::showFooter) {
                    ImGui::SetCursorScreenPos(ImVec2(wp.x, footerTop));
                    Footer(ws.x);
                }

                ProfilePopup();
                UnloadModal();

                // Capture the final, post-drag rectangle so the rail can follow
                // the shell in the same frame.
                shellPos = ImGui::GetWindowPos();
                shellSize = ImGui::GetWindowSize();
            }
            ImGui::End();
            ImGui::PopStyleVar(3);

            // Publish the live shell rectangle so the navigation rail (a
            // separate window) can dock against it and travel with the menu.
            Menu::g_shellPos = shellPos;
            Menu::g_shellSize = shellSize;

            Anim::g_alpha = 1.f;
            Sidebar::Render(alpha > 0.001f, dt);
            SearchScrimOverlay(shellPos, shellSize);
            Search::Render(shellPos, shellSize);
            Anim::g_alpha = 1.f;
        }

        inline void Overlays() {}

    } // namespace UIRender
} // namespace Menu
