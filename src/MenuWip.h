// MenuWip.h — Kroshik v7 · Home, Appearance, Credits and the minimalist
// module-status page.
//
// ┌──────────────────────────────────────────────────────────────────────┐
// │  MODULE STATUS — one word per module, right here.                     │
// │                                                                      │
// │      READY  → the real page is shown                                 │
// │      BETA   → usable, still being polished (dev page + BETA badge)   │
// │      WORK   → in development (dev page)                              │
// │      SOON   → planned (dev page)                                     │
// │                                                                      │
// │  Example:   constexpr Status page_Legit = BETA;                      │
// └──────────────────────────────────────────────────────────────────────┘
#pragma once
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuWidgets.h"
#include "MenuNav.h"
#include "MenuLang.h"
#include "MenuIcons.h"
#include "MenuPerf.h"
#include "Menu.h"
#include "Config.h"
#include "imgui/imgui.h"
#include <cstdio>
#include <cstring>
#include <cmath>

namespace Menu {
    namespace Dev {

        enum Status : int {
            READY = 0,
            BETA,
            WORK,
            SOON
        };

        // ═══════════════════════════════════════════════════════════════
        //  ★ PER-MODULE FLAGS ★
        //  Change a single word to move a module onto the status page.
        // ═══════════════════════════════════════════════════════════════
        constexpr Status page_Home = READY;
        constexpr Status page_Rage = SOON;
        constexpr Status page_Legit = READY;
        constexpr Status page_Trigger = SOON;
        constexpr Status page_AntiAim = SOON;
        constexpr Status page_Visuals = READY;
        constexpr Status page_Box = READY;
        constexpr Status page_Info = READY;
        constexpr Status page_Chams = WORK;
        constexpr Status page_Skeleton = READY;
        constexpr Status page_Status = READY;
        constexpr Status page_Arrows = READY;
        constexpr Status page_Colors = READY;
        constexpr Status page_EspLayout = READY;
        constexpr Status page_World = SOON;
        constexpr Status page_Removals = READY;
        constexpr Status page_Movement = SOON;
        constexpr Status page_View = READY;
        constexpr Status page_Physics = READY;
        constexpr Status page_Sounds = READY;
        constexpr Status page_Chat = SOON;
        constexpr Status page_Bomb = BETA;
        constexpr Status page_Spec = BETA;
        constexpr Status page_AiChat = READY;
        constexpr Status page_AiSettings = READY;
        constexpr Status page_AiKnowledge = BETA;
        constexpr Status page_Profiles = BETA;
        constexpr Status page_Binds = BETA;
        constexpr Status page_Layout = READY;
        constexpr Status page_Animations = READY;
        constexpr Status page_Language = READY;
        constexpr Status page_Watermark = READY;
        constexpr Status page_Changelog = READY;
        constexpr Status page_Scripts = WORK;
        constexpr Status page_Debug = READY;
        constexpr Status page_Appearance = READY;
        constexpr Status page_Credits = READY;

        inline Status StatusOf(int page) {
            switch (page) {
            case Nav::PAGE_HOME:         return page_Home;
            case Nav::PAGE_RAGE:         return page_Rage;
            case Nav::PAGE_LEGIT:        return page_Legit;
            case Nav::PAGE_TRIGGER:      return page_Trigger;
            case Nav::PAGE_ANTIAIM:      return page_AntiAim;
            case Nav::PAGE_VISUALS:      return page_Visuals;
            case Nav::PAGE_ESP_BOX:      return page_Box;
            case Nav::PAGE_ESP_INFO:     return page_Info;
            case Nav::PAGE_ESP_CHAMS:    return page_Chams;
            case Nav::PAGE_ESP_SKELETON: return page_Skeleton;
            case Nav::PAGE_ESP_STATUS:   return page_Status;
            case Nav::PAGE_ESP_ARROWS:   return page_Arrows;
            case Nav::PAGE_ESP_COLORS:   return page_Colors;
            case Nav::PAGE_ESP_LAYOUT:   return page_EspLayout;
            case Nav::PAGE_WORLD:        return page_World;
            case Nav::PAGE_REMOVALS:     return page_Removals;
            case Nav::PAGE_MOVEMENT:     return page_Movement;
            case Nav::PAGE_VIEW:         return page_View;
            case Nav::PAGE_PHYSICS:      return page_Physics;
            case Nav::PAGE_SOUNDS:       return page_Sounds;
            case Nav::PAGE_CHAT:         return page_Chat;
            case Nav::PAGE_BOMB:         return page_Bomb;
            case Nav::PAGE_SPEC:         return page_Spec;
            case Nav::PAGE_AI_CHAT:      return page_AiChat;
            case Nav::PAGE_AI_SETTINGS:  return page_AiSettings;
            case Nav::PAGE_AI_KNOWLEDGE: return page_AiKnowledge;
            case Nav::PAGE_PROFILES:     return page_Profiles;
            case Nav::PAGE_BINDS:        return page_Binds;
            case Nav::PAGE_LAYOUT:       return page_Layout;
            case Nav::PAGE_ANIMATIONS:   return page_Animations;
            case Nav::PAGE_LANGUAGE:     return page_Language;
            case Nav::PAGE_WATERMARK:    return page_Watermark;
            case Nav::PAGE_CHANGELOG:    return page_Changelog;
            case Nav::PAGE_SCRIPTS:      return page_Scripts;
            case Nav::PAGE_DEBUG:        return page_Debug;
            case Nav::PAGE_APPEARANCE:   return page_Appearance;
            case Nav::PAGE_CREDITS:      return page_Credits;
            default:                     return READY;
            }
        }

        inline bool Flagged(int page) { return StatusOf(page) != READY; }

        inline const char* StatusKey(Status s) {
            switch (s) {
            case BETA: return "dev.beta";
            case WORK: return "dev.work";
            case SOON: return "dev.soon";
            default:   return "dev.ready";
            }
        }
        inline const char* StatusLabel(Status s) { return Lang::T(StatusKey(s)); }

        inline const char* StatusTitle(Status s) {
            switch (s) {
            case BETA: return Lang::T("dev.beta.title");
            case WORK: return Lang::T("dev.work.title");
            case SOON: return Lang::T("dev.soon.title");
            default:   return Lang::T("dev.ready.title");
            }
        }
        inline const char* StatusSub(Status s) {
            switch (s) {
            case BETA: return Lang::T("dev.beta.sub");
            case WORK: return Lang::T("dev.work.sub");
            case SOON: return Lang::T("dev.soon.sub");
            default:   return Lang::T("dev.ready.sub");
            }
        }
        inline float StatusProgress(Status s) {
            switch (s) {
            case BETA: return 0.86f;
            case WORK: return 0.58f;
            case SOON: return 0.14f;
            default:   return 1.f;
            }
        }
        inline ImU32 StatusColor(Status s) {
            switch (s) {
            case BETA: return Style::U32(Style::COLOR_INFO);
            case WORK: return Style::U32(Style::COLOR_WARNING);
            case SOON: return Style::U32(Style::COLOR_VIOLET);
            default:   return Style::U32(Style::COLOR_SUCCESS);
            }
        }

        inline int& PetCount() { static int v = 0; return v; }

    } // namespace Dev

    namespace Pages {

        using namespace Style;
        using namespace W;

        // ═══════════════════════════════════════════════════════════════
        //  SHARED HEADING
        // ═══════════════════════════════════════════════════════════════
        inline void DevHeading(const char* kicker, const char* title,
            const char* subtitle, const char* iconName) {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            const float H = 82.f;
            ImU32 accent = W::Col::Accent();

            dl->AddRectFilled(p, ImVec2(p.x + w, p.y + H),
                W::Col::F4(SURFACE_PANEL, 0.55f), W::RadCard());
            dl->AddRectFilledMultiColor(
                ImVec2(p.x + W::RadCard(), p.y),
                ImVec2(p.x + w - W::RadCard(), p.y + H),
                W::Col::A(accent, 18), W::Col::A(accent, 2),
                W::Col::A(accent, 2), W::Col::A(accent, 8));
            dl->AddRect(p, ImVec2(p.x + w, p.y + H),
                W::Col::F4(BORDER_DEFAULT), W::RadCard(), 0, 1.f);

            ImVec2 ip(p.x + 16.f, p.y + 18.f);
            dl->AddRectFilled(ip, ImVec2(ip.x + 40.f, ip.y + 40.f),
                W::Col::A(accent, 26), 12.f);
            dl->AddRect(ip, ImVec2(ip.x + 40.f, ip.y + 40.f),
                W::Col::A(accent, 70), 12.f, 0, 1.f);
            Icons::IconDrawCenter(iconName, ip.x + 20.f, ip.y + 20.f, 19.f,
                W::Col::A(accent, 245));

            Text(F_Semi(), FS_Small(), ImVec2(ip.x + 54.f, p.y + 15.f),
                W::Col::A(accent, 215), kicker);
            Text(F_Title(), FS_Title(), ImVec2(ip.x + 54.f, p.y + 28.f),
                W::Col::F4(TEXT_PRIMARY), title);
            Text(F_Medium(), FS_Small(), ImVec2(ip.x + 54.f, p.y + 52.f),
                W::Col::F4(TEXT_MUTED), subtitle);

            ImGui::Dummy(ImVec2(w, H + 10.f));
        }

        // ═══════════════════════════════════════════════════════════════
        //  HOME — quiet command deck
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Home() {
            ImGui::PushID("page_home");
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImU32 accent = W::Col::Accent();

            // ── greeting
            {
                ImVec2 p = ImGui::GetCursorScreenPos();
                float w = ImGui::GetContentRegionAvail().x;
                const float H = 92.f;
                dl->AddRectFilled(p, ImVec2(p.x + w, p.y + H),
                    W::Col::F4(SURFACE_CARD), W::RadCard());
                dl->AddRectFilledMultiColor(
                    ImVec2(p.x + W::RadCard(), p.y),
                    ImVec2(p.x + w - W::RadCard(), p.y + H),
                    W::Col::A(accent, 18), W::Col::A(accent, 3),
                    W::Col::A(accent, 2), W::Col::A(accent, 8));
                dl->AddRect(p, ImVec2(p.x + w, p.y + H),
                    W::Col::F4(BORDER_DEFAULT), W::RadCard(), 0, 1.f);

                Text(F_Semi(), FS_Small(), ImVec2(p.x + 18.f, p.y + 15.f),
                    W::Col::A(accent, 220), Lang::T("home.welcome"));

                char hello[96];
                snprintf(hello, sizeof(hello), Lang::T("home.hello"),
                    Menu::User::Name);
                Text(F_Title(), FONT_SIZE_HERO, ImVec2(p.x + 18.f, p.y + 29.f),
                    W::Col::F4(TEXT_PRIMARY), hello);
                Text(F_Medium(), FS_Small(), ImVec2(p.x + 18.f, p.y + 57.f),
                    W::Col::F4(TEXT_SECONDARY), Lang::T("home.subtitle"));

                float chipY = p.y + H - 24.f;
                float cx = p.x + 18.f;
                W::ChipAt(ImVec2(cx, chipY), Lang::T("home.chip_version"),
                    accent, true);
                cx += W::CalcText(F_Medium(), FS_Small(),
                    Lang::T("home.chip_version")).x + 20.f;
                W::ChipAt(ImVec2(cx, chipY), Lang::T("home.chip_local"),
                    W::Col::F4(COLOR_SUCCESS), false);

                ImGui::Dummy(ImVec2(w, H + 10.f));
            }

            // ── quick actions
            if (UI::showQuickActions) {
                W::Section(Lang::T("home.quick"), "zap");
                float avail = ImGui::GetContentRegionAvail().x;
                float gap = 8.f;
                float tw = (avail - gap * 3.f) / 4.f;
                if (tw < 70.f) tw = 70.f;
                const float th = 58.f;
                struct Q { const char* id; const char* icon; int page; };
                static const Q q[] = {
                    { "q_rage", "target", Nav::PAGE_RAGE },
                    { "q_vis",  "eye",    Nav::PAGE_VISUALS },
                    { "q_prof", "folder", Nav::PAGE_PROFILES },
                    { "q_look", "palette",Nav::PAGE_APPEARANCE },
                };
                for (int i = 0; i < 4; ++i) {
                    if (i) ImGui::SameLine(0, gap);
                    if (W::Tile(q[i].id, q[i].icon, Nav::PageLabel(q[i].page),
                        nullptr, ImVec2(tw, th)))
                        Nav::SetPage(q[i].page);
                }
                W::Spacer(8.f);
            }

            // ── pinned + recent
            float avail = ImGui::GetContentRegionAvail().x;
            float colW = (avail - 12.f) * 0.5f;

            ImGui::BeginChild("##home_pins", ImVec2(colW, 0),
                ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            W::Section(Lang::T("home.pinned"), "pin");
            if (Nav::PinnedCount() == 0) {
                W::Label(Lang::T("home.empty_pins"));
            }
            for (int i = 0; i < Nav::PinnedCount() && i < 8; ++i) {
                int pg = Nav::PinnedAt(i);
                if (pg == Nav::PAGE_HOME) continue;
                ImGui::PushID(pg);
                ImVec2 rp = ImGui::GetCursorScreenPos();
                float rw = ImGui::GetContentRegionAvail().x;
                const float RH = 30.f;
                ImGui::InvisibleButton("##pinrow", ImVec2(rw, RH));
                bool hov = ImGui::IsItemHovered();
                bool clk = ImGui::IsItemClicked();
                float hv = Anim::HoverAnim(ImGui::GetID("##pinrow"), hov);
                if (hv > 0.01f)
                    dl->AddRectFilled(rp, ImVec2(rp.x + rw, rp.y + RH),
                        W::Col::A(IM_COL32(255, 255, 255, 255), (int)(hv * 10.f)),
                        6.f);
                Icons::IconDrawCenter(Nav::PageIcon(pg), rp.x + 10.f,
                    rp.y + RH * 0.5f, 13.f,
                    Anim::MixCol(W::Col::F4(TEXT_MUTED),
                        W::Col::A(accent, 255), hv));
                Text(F_Medium(), FS_Body(), ImVec2(rp.x + 24.f,
                    rp.y + (RH - FS_Body()) * 0.5f),
                    W::Col::F4(TEXT_SECONDARY), Nav::PageLabel(pg));
                if (clk) Nav::SetPage(pg);
                ImGui::SameLine(rw - 22.f);
                if (W::IconBtn("unpin", "pin-off", 18.f, Lang::T("label.unpin")))
                    Nav::UnpinPage(pg);
                ImGui::PopID();
            }
            ImGui::EndChild();

            ImGui::SameLine(0, 12.f);
            ImGui::BeginChild("##home_recent", ImVec2(0, 0),
                ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            W::Section(Lang::T("home.recent"), "clock");
            if (Nav::RecentCount() <= 1) {
                W::Label(Lang::T("home.empty_recent"));
            }
            for (int i = 0; i < Nav::RecentCount() && i < 6; ++i) {
                int pg = Nav::RecentAt(i);
                if (pg == Nav::PAGE_HOME) continue;
                ImGui::PushID(2000 + pg);
                ImVec2 rp = ImGui::GetCursorScreenPos();
                float rw = ImGui::GetContentRegionAvail().x;
                const float RH = 28.f;
                ImGui::InvisibleButton("##rec", ImVec2(rw, RH));
                bool hov = ImGui::IsItemHovered();
                bool clk = ImGui::IsItemClicked();
                float hv = Anim::HoverAnim(ImGui::GetID("##rec"), hov);
                if (hv > 0.01f)
                    dl->AddRectFilled(rp, ImVec2(rp.x + rw, rp.y + RH),
                        W::Col::A(IM_COL32(255, 255, 255, 255), (int)(hv * 9.f)),
                        6.f);
                Icons::IconDrawCenter(Nav::PageIcon(pg), rp.x + 10.f,
                    rp.y + RH * 0.5f, 12.f, W::Col::F4(TEXT_MUTED));
                Text(F_Body(), FS_Body(), ImVec2(rp.x + 24.f,
                    rp.y + (RH - FS_Body()) * 0.5f),
                    Anim::MixCol(W::Col::F4(TEXT_MUTED),
                        W::Col::F4(TEXT_PRIMARY), hv), Nav::PageLabel(pg));
                if (clk) Nav::SetPage(pg);
                ImGui::PopID();
            }
            ImGui::EndChild();

            // ── local session strip — live, useful information instead of a
            //    large black void under the pinned/recent columns.
            W::Section(Lang::T("home.session"), "activity");
            {
                ImVec2 sp = ImGui::GetCursorScreenPos();
                float sw = ImGui::GetContentRegionAvail().x;
                const float SH = 64.f;
                dl->AddRectFilled(sp, ImVec2(sp.x + sw, sp.y + SH),
                    W::Col::F4(SURFACE_CARD), W::RadCard());
                dl->AddRectFilledMultiColor(
                    ImVec2(sp.x + W::RadCard(), sp.y),
                    ImVec2(sp.x + sw - W::RadCard(), sp.y + SH * 0.55f),
                    W::Col::A(accent, 12), W::Col::A(accent, 3),
                    IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));
                dl->AddRect(sp, ImVec2(sp.x + sw, sp.y + SH),
                    W::Col::F4(BORDER_DEFAULT), W::RadCard(), 0, 1.f);

                TextRight(F_Medium(), FS_Small(), sp.x + sw - 14.f, sp.y + 7.f,
                    W::Col::A(accent, 180), Lang::T("home.session_hint"));

                char fps[24], pins[24], profBuf[20];
                snprintf(fps, sizeof(fps), "%.0f", Perf::GetFPS());
                snprintf(pins, sizeof(pins), "%d", Nav::PinnedCount());
                const std::string& prof = Config::CurrentProfile();
                snprintf(profBuf, sizeof(profBuf), "%.12s",
                    prof.empty() ? Lang::T("home.default_profile") : prof.c_str());

                const char* values[4] = {
                    profBuf, fps, pins, GetThemeName(UI::theme) };
                const char* labels[4] = {
                    Lang::T("home.stat_profile"), Lang::T("home.stat_fps"),
                    Lang::T("home.stat_pins"), Lang::T("home.stat_theme") };

                float cellW = (sw - 28.f) * 0.25f;
                for (int i = 0; i < 4; ++i) {
                    float cx = sp.x + 14.f + cellW * (float)i;
                    if (i > 0)
                        dl->AddLine(ImVec2(cx - 8.f, sp.y + 26.f),
                            ImVec2(cx - 8.f, sp.y + SH - 10.f),
                            W::Col::F4(BORDER_SOFT), 1.f);
                    Text(F_Medium(), 10.f, ImVec2(cx, sp.y + 24.f),
                        W::Col::F4(TEXT_MUTED), labels[i]);
                    Text(F_Semi(), FS_Body(), ImVec2(cx, sp.y + 39.f),
                        W::Col::F4(TEXT_PRIMARY), values[i]);
                }
                ImGui::Dummy(ImVec2(sw, SH + 4.f));
            }

            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  APPEARANCE — only settings that genuinely drive the shell
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Appearance() {
            ImGui::PushID("page_appearance");
            DevHeading(Lang::T("appearance.kicker"), Lang::T("appearance.title"),
                Lang::T("appearance.subtitle"), "palette");

            float avail = ImGui::GetContentRegionAvail().x;
            float colW = (avail - 14.f) * 0.5f;

            ImGui::BeginChild("##app_l", ImVec2(colW, 0),
                ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);

            // ── palette
            W::Section(Lang::T("section.accents"), "sparkles");
            {
                const float SW = 34.f, SH = 34.f, GAP = 8.f;
                int perRow = (int)((ImGui::GetContentRegionAvail().x + GAP) /
                    (SW + GAP));
                if (perRow < 1) perRow = 1;
                for (int i = 0; i < THEME_COUNT; ++i) {
                    if (i % perRow) ImGui::SameLine(0, GAP);
                    ImGui::PushID(300 + i);
                    ImVec2 p = ImGui::GetCursorScreenPos();
                    ImGui::InvisibleButton("##pal", ImVec2(SW, SH));
                    bool hov = ImGui::IsItemHovered();
                    bool clk = ImGui::IsItemClicked();
                    const Palette& pal = GetPalette(i);
                    bool sel = (UI::theme == i);
                    ImU32 c = ImGui::ColorConvertFloat4ToU32(
                        ImVec4(pal.accent[0], pal.accent[1], pal.accent[2], 1.f));
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    dl->AddRectFilled(p, ImVec2(p.x + SW, p.y + SH), c,
                        sel ? 11.f : 9.f);
                    dl->AddRect(p, ImVec2(p.x + SW, p.y + SH),
                        sel ? IM_COL32(255, 255, 255, 220)
                        : IM_COL32(255, 255, 255, hov ? 90 : 24),
                        sel ? 11.f : 9.f, 0, sel ? 2.f : 1.f);
                    if (sel)
                        Icons::IconDrawCenter("check", p.x + SW * 0.5f,
                            p.y + SH * 0.5f, 14.f, IM_COL32(20, 18, 16, 255));
                    if (clk) UI::theme = i;
                    ImGui::PopID();
                }
                W::Spacer(6.f);
                Text(F_Medium(), FS_Small(), ImGui::GetCursorScreenPos(),
                    W::Col::F4(TEXT_MUTED), GetThemeName(UI::theme));
                W::Spacer(14.f);
            }

            // ── interface
            W::Section(Lang::T("section.interface"), "layout");
            W::Toggle(Lang::T("label.show_header"), &UI::showHeader);
            W::Toggle(Lang::T("label.show_footer"), &UI::showFooter);
            W::Toggle(Lang::T("label.show_breadcrumb"), &UI::showBreadcrumb);
            W::Toggle(Lang::T("label.show_status"), &UI::showStatus);
            W::Toggle(Lang::T("label.show_search"), &UI::showSearch);
            W::Toggle(Lang::T("label.show_pin_buttons"), &UI::showPinButtons);
            W::Toggle(Lang::T("label.show_quick_actions"), &UI::showQuickActions);
            W::Toggle(Lang::T("label.show_preview"), &UI::showPreview);
            W::Toggle(Lang::T("label.show_page_badges"), &UI::showPageBadges);
            W::Toggle(Lang::T("label.compact_mode"), &UI::compactMode);

            // ── motion
            W::Section(Lang::T("section.motion"), "sparkles");
            W::Toggle(Lang::T("label.anim_enabled"), &AnimCfg::Enabled());
            {
                static const char* presets[Anim::PRESET_COUNT] = {
                    Lang::T("label.anim_off"), Lang::T("label.anim_slow"),
                    Lang::T("label.anim_normal"), Lang::T("label.anim_fast")
                };
                W::Dropdown(Lang::T("label.anim_preset"), &AnimCfg::Preset(),
                    presets, Anim::PRESET_COUNT);
            }
            W::SliderF(Lang::T("label.anim_speed"), &AnimCfg::GlobalSpeed,
                0.25f, 3.0f, "%.2f");
            W::Toggle(Lang::T("label.animated_open"), &UI::animatedOpen);
            W::Toggle(Lang::T("label.reduce_motion"), &UI::reduceMotion);

            ImGui::EndChild();
            ImGui::SameLine(0, 14.f);
            ImGui::BeginChild("##app_r", ImVec2(0, 0),
                ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);

            // ── sidebar
            W::Section(Lang::T("section.sidebar"), "panel-left");
            {
                static const char* docks[4] = {
                    Lang::T("dock.left"), Lang::T("dock.right"),
                    Lang::T("dock.top"), Lang::T("dock.bottom")
                };
                W::Dropdown(Lang::T("label.sidebar_dock"), &UI::sidebarDock,
                    docks, 4);
            }
            W::SliderF(Lang::T("label.sidebar_width"), &UI::sidebarWidth,
                168.f, 280.f, "%.0f");
            W::SliderF(Lang::T("label.sidebar_gap"), &UI::sidebarGap,
                4.f, 40.f, "%.0f");
            W::Toggle(Lang::T("label.sidebar_collapsed"), &UI::sidebarCollapsed);
            W::Toggle(Lang::T("label.sidebar_icons"), &UI::sidebarShowIcons);
            W::Toggle(Lang::T("label.sidebar_labels"), &UI::sidebarShowLabels);
            W::Toggle(Lang::T("label.sidebar_search"), &UI::sidebarShowSearch);
            W::Toggle(Lang::T("label.sidebar_pinned"), &UI::sidebarShowPinned);
            W::Toggle(Lang::T("label.sidebar_profile"), &UI::sidebarShowProfile);
            W::Toggle(Lang::T("label.sidebar_recents"), &UI::showRecentPages);
            W::Toggle(Lang::T("label.show_dev_badges"), &UI::showDevBadges);

            // ── atmosphere
            W::Section(Lang::T("section.atmosphere"), "layers");
            {
                static const char* bgs[4] = {
                    Lang::T("bg.obsidian"), Lang::T("bg.graphite"),
                    Lang::T("bg.midnight"), Lang::T("bg.carbon")
                };
                W::Dropdown(Lang::T("label.background"), &UI::backgroundStyle,
                    bgs, 4);
            }
            {
                static const char* headings[3] = {
                    Lang::T("heading.hero"), Lang::T("heading.compact"),
                    Lang::T("heading.hidden")
                };
                W::Dropdown(Lang::T("label.page_heading"),
                    &UI::pageHeadingStyle, headings, 3);
            }
            W::SliderF(Lang::T("label.preview_width"), &UI::previewWidth,
                190.f, 300.f, "%.0f");
            W::SliderF(Lang::T("label.aurora"), &UI::auroraIntensity,
                0.f, 2.f, "%.2f");
            W::SliderF(Lang::T("label.grain"), &UI::grainIntensity,
                0.f, 1.5f, "%.2f");
            W::SliderF(Lang::T("label.glow"), &UI::glowIntensity,
                0.f, 2.f, "%.2f");
            W::SliderF(Lang::T("label.vignette"), &UI::vignetteIntensity,
                0.f, 1.5f, "%.2f");
            W::Toggle(Lang::T("label.background_grid"), &UI::backgroundGrid);

            W::Spacer(4.f);
            if (W::Btn(Lang::T("btn.reset"), ImVec2(-1, 28), W::BTN_GHOST,
                "rotate-ccw")) {
                UI::theme = 0;
                UI::showHeader = true;
                UI::showFooter = true;
                UI::showBreadcrumb = true;
                UI::showStatus = true;
                UI::showSearch = true;
                UI::showPinButtons = true;
                UI::showQuickActions = true;
                UI::showPreview = true;
                UI::showPageBadges = true;
                UI::compactMode = false;
                UI::sidebarDock = DOCK_LEFT;
                UI::sidebarWidth = SIDEBAR_WIDTH;
                UI::sidebarGap = 10.f;
                UI::sidebarCollapsed = false;
                UI::sidebarShowIcons = true;
                UI::sidebarShowLabels = true;
                UI::sidebarShowSearch = true;
                UI::sidebarShowPinned = true;
                UI::sidebarShowProfile = true;
                UI::showRecentPages = true;
                UI::showDevBadges = true;
                UI::backgroundStyle = 0;
                UI::pageHeadingStyle = 0;
                UI::auroraIntensity = 1.f;
                UI::grainIntensity = 0.55f;
                UI::glowIntensity = 1.f;
                UI::vignetteIntensity = 0.75f;
                UI::backgroundGrid = false;
            }

            ImGui::EndChild();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  MODULE STATUS — shown instead of a flagged module's page
        // ═══════════════════════════════════════════════════════════════
        inline void Page_DevStatus(int page) {
            ImGui::PushID(4000 + page);
            Dev::Status st = Dev::StatusOf(page);
            ImU32 sc = Dev::StatusColor(st);
            ImU32 accent = W::Col::Accent();
            ImDrawList* dl = ImGui::GetWindowDrawList();

            ImVec2 p = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            const float H = 208.f;

            dl->AddRectFilled(p, ImVec2(p.x + w, p.y + H),
                W::Col::F4(SURFACE_CARD), W::RadCard());
            dl->AddRectFilledMultiColor(
                ImVec2(p.x + W::RadCard(), p.y),
                ImVec2(p.x + w - W::RadCard(), p.y + H),
                W::Col::A(sc, 20), W::Col::A(sc, 3),
                W::Col::A(accent, 3), W::Col::A(accent, 8));
            dl->AddRect(p, ImVec2(p.x + w, p.y + H),
                W::Col::F4(BORDER_DEFAULT), W::RadCard(), 0, 1.f);
            dl->AddRectFilled(ImVec2(p.x + 1.f, p.y + 18.f),
                ImVec2(p.x + 4.f, p.y + H - 18.f), W::Col::A(sc, 220), 2.f);

            ImVec2 ip(p.x + 20.f, p.y + 22.f);
            dl->AddRectFilled(ip, ImVec2(ip.x + 44.f, ip.y + 44.f),
                W::Col::A(sc, 26), 13.f);
            dl->AddRect(ip, ImVec2(ip.x + 44.f, ip.y + 44.f),
                W::Col::A(sc, 80), 13.f, 0, 1.f);
            Icons::IconDrawCenter(Nav::PageIcon(page), ip.x + 22.f, ip.y + 22.f,
                20.f, W::Col::A(sc, 245));

            Text(F_Semi(), FS_Small(), ImVec2(ip.x + 58.f, p.y + 18.f),
                W::Col::A(sc, 230), Lang::T("dev.kicker"));
            Text(F_Title(), FS_Title(), ImVec2(ip.x + 58.f, p.y + 32.f),
                W::Col::F4(TEXT_PRIMARY), Nav::PageLabel(page));

            // status chip
            {
                const char* label = Dev::StatusLabel(st);
                ImVec2 ts = W::CalcText(F_Semi(), FS_Small(), label);
                float cw = ts.x + 18.f;
                ImVec2 cp(ip.x + 58.f, p.y + 58.f);
                dl->AddRectFilled(cp, ImVec2(cp.x + cw, cp.y + 19.f),
                    W::Col::A(sc, 26), 6.f);
                dl->AddRect(cp, ImVec2(cp.x + cw, cp.y + 19.f),
                    W::Col::A(sc, 90), 6.f, 0, 1.f);
                dl->AddCircleFilled(ImVec2(cp.x + 9.f, cp.y + 9.5f), 2.4f,
                    W::Col::A(sc, 240), 10);
                Text(F_Semi(), FS_Small(), ImVec2(cp.x + 15.f, cp.y + 4.f),
                    W::Col::A(sc, 245), label);
            }

            Text(F_Body(), FS_Small(), ImVec2(p.x + 20.f, p.y + 88.f),
                W::Col::F4(TEXT_SECONDARY), Dev::StatusSub(st));
            Text(F_Body(), FS_Small(), ImVec2(p.x + 20.f, p.y + 104.f),
                W::Col::F4(TEXT_MUTED), Lang::T("dev.note"));

            // progress
            {
                ImGuiID gid = ImGui::GetID("##devprog");
                float target = Dev::StatusProgress(st);
                float shown = Anim::ValueAnim(gid, target, 0.8f);
                float bx = p.x + 20.f;
                float bw = w - 40.f;
                float by = p.y + 138.f;
                dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + 6.f),
                    IM_COL32(26, 28, 35, 255), 3.f);
                if (shown > 0.001f)
                    dl->AddRectFilled(ImVec2(bx, by),
                        ImVec2(bx + bw * shown, by + 6.f),
                        W::Col::A(sc, 235), 3.f);
                char pct[16];
                snprintf(pct, sizeof(pct), "%d%%", (int)(target * 100.f + 0.5f));
                Text(F_Semi(), FS_Small(),
                    ImVec2(bx + bw - W::CalcText(F_Semi(), FS_Small(), pct).x,
                        by + 14.f), W::Col::A(sc, 220), pct);
            }

            // actions
            ImGui::SetCursorScreenPos(ImVec2(p.x + 20.f, p.y + H - 42.f));
            if (W::Btn(Lang::T("dev.back"), ImVec2(132.f, 28.f), W::BTN_PRIMARY,
                "arrow-left")) {
                Nav::SetPage(Nav::PAGE_HOME);
                Nav::SetCategory(Nav::CAT_HOME);
            }
            ImGui::SameLine(0, 8.f);
            W::Tag(Dev::StatusTitle(st), sc);

            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + H + 8.f));
            ImGui::Dummy(ImVec2(w, 1.f));
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  CREDITS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Credits() {
            ImGui::PushID("page_credits");
            DevHeading(Lang::T("credits.kicker"), Lang::T("credits.title"),
                Lang::T("credits.subtitle"), "crown");

            float avail = ImGui::GetContentRegionAvail().x;
            float colW = (avail - 14.f) * 0.5f;
            ImGui::BeginChild("##cred_l", ImVec2(colW, 0),
                ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            W::Section(Lang::T("credits.team"), "user");
            {
                struct Person { const char* name; const char* roleKey; const char* icon; };
                static const Person people[] = {
                    { "paniC",    "credits.role.code",      "crown" },
                    { "Carrot",   "credits.role.mascot",    "cat" },
                    { "Compiler", "credits.role.antagonist", "terminal" },
                    { "ImGui",    "credits.role.imgui",     "grid" },
                };
                for (auto& person : people) {
                    ImVec2 pos = ImGui::GetCursorScreenPos();
                    float w = ImGui::GetContentRegionAvail().x;
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + 44.f),
                        W::Col::A(IM_COL32(255, 255, 255, 255), 5), 8.f);
                    dl->AddRectFilled(ImVec2(pos.x + 8.f, pos.y + 8.f),
                        ImVec2(pos.x + 36.f, pos.y + 36.f),
                        W::Col::A(W::Col::Accent(), 24), 8.f);
                    Icons::IconDrawCenter(person.icon, pos.x + 22.f, pos.y + 22.f,
                        15.f, W::Col::A(W::Col::Accent(), 240));
                    Text(F_Semi(), FS_Body(), ImVec2(pos.x + 46.f, pos.y + 8.f),
                        W::Col::F4(TEXT_PRIMARY), person.name);
                    Text(F_Body(), FS_Small(), ImVec2(pos.x + 46.f, pos.y + 24.f),
                        W::Col::F4(TEXT_MUTED), Lang::T(person.roleKey));
                    ImGui::Dummy(ImVec2(w, 50.f));
                }
            }
            ImGui::EndChild();

            ImGui::SameLine(0, 14.f);
            ImGui::BeginChild("##cred_r", ImVec2(0, 0),
                ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            W::Section(Lang::T("credits.legal"), "file-text");
            W::Label(Lang::T("credits.legal_text"));
            W::Spacer(8.f);
            W::Section(Lang::T("credits.easter"), "party-popper");
            {
                static int taps = 0;
                Text(F_Body(), FS_Small(), ImGui::GetCursorScreenPos(),
                    W::Col::F4(TEXT_SECONDARY),
                    taps < 5 ? Lang::T("credits.secret_hint")
                    : Lang::T("credits.secret_found"));
                W::Spacer(18.f);
                if (W::Btn(Lang::T("credits.press"), ImVec2(-1, 30),
                    W::BTN_GHOST, "wand"))
                    ++taps;
                if (taps >= 5) {
                    W::Spacer(4.f);
                    W::Tag(Lang::T("credits.certified"),
                        W::Col::F4(COLOR_SUCCESS));
                }
            }
            ImGui::EndChild();
            ImGui::PopID();
        }

    } // namespace Pages
} // namespace Menu
