// MenuPages.h — Kroshik v5 · unique IDs per page (fixed ImGui ID collisions)
#pragma once
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuWidgets.h"
#include "MenuNav.h"
#include "MenuLang.h"
#include "MenuIcons.h"
#include "MenuChangelog.h"
#include "Menu.h"
#include "Misc.h"
#include "AutoPeek.h"
#include "CreateMoveHook.h"
#include "Config.h"
#include "Watermark.h"
#include "Unload.h"
#include "Assets.h"
#include "NetName.h"
#include "MenuWip.h"
#include "imgui/imgui.h"
#include "AI/MenuAI.h"
#include "AI/ChatEngine.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <unordered_map>
#include <utility>


namespace Menu {
    namespace Pages {

        using namespace Style;
        using namespace W;

        // ═══════════════════════════════════════════════════════════════
        //  LOCAL COLOR HELPERS
        // ═══════════════════════════════════════════════════════════════
        namespace Col {
            inline ImU32 F4(const float c[4], float aMul = 1.f) {
                return ImGui::ColorConvertFloat4ToU32(
                    ImVec4(c[0], c[1], c[2], c[3] * aMul * Anim::g_alpha));
            }
            inline ImVec4 V4(const float c[4], float aMul = 1.f) {
                return ImVec4(c[0], c[1], c[2], c[3] * aMul);
            }
            inline ImVec4 V4(ImU32 col) {
                return ImGui::ColorConvertU32ToFloat4(col);
            }
            inline ImVec4 V4(ImU32 col, float aMul) {
                ImVec4 c = ImGui::ColorConvertU32ToFloat4(col);
                c.w *= aMul;
                return c;
            }
            inline ImVec4 V4(const ImVec4& c) { return c; }

            inline ImU32 A(ImU32 col, int a) {
                int aa = (int)(a * Anim::g_alpha);
                if (aa < 0) aa = 0;
                if (aa > 255) aa = 255;
                return (col & 0x00FFFFFF) | ((aa & 0xFF) << 24);
            }
            inline ImU32 A(ImU32 col, float a) {
                return A(col, (int)(a * 255.f));
            }
        }

        // ═══════════════════════════════════════════════════════════════
        //  COLUMNS — ★ уникальные имена child-окон на страницу
        // ═══════════════════════════════════════════════════════════════
        static int s_colCount = 0;

        // ★ colScope — уникальный префикс страницы (например, "page_rage")
        inline void Col0Begin(const char* colScope, float colW = 0.f) {
            if (colW <= 0.f) {
                float avail = ImGui::GetContentRegionAvail().x;
                colW = (avail - 16.f) * 0.5f;
            }
            char id[64];
            snprintf(id, sizeof(id), "##col0_%s", colScope);
            ImGui::BeginChild(id, ImVec2(colW, 0),
                ImGuiChildFlags_AutoResizeY,
                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            s_colCount = 1;
        }

        inline void Col1Begin(const char* colScope) {
            if (s_colCount == 1) {
                // Close the previous column safely: a page may legitimately end
                // on a SetCursorPos()/SetCursorScreenPos() call, and ImGui 1.92
                // asserts if EndChild() follows without an item.
                ImGui::Dummy(ImVec2(0.f, 0.f));
                ImGui::EndChild();
                ImGui::SameLine(0, 16.f);
            }
            char id[64];
            snprintf(id, sizeof(id), "##col1_%s", colScope);
            float avail = ImGui::GetContentRegionAvail().x;
            ImGui::BeginChild(id, ImVec2(avail, 0),
                ImGuiChildFlags_AutoResizeY,
                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            s_colCount = 2;
        }

        inline void ColEnd() {
            if (s_colCount > 0) {
                ImGui::Dummy(ImVec2(0.f, 0.f));
                ImGui::EndChild();
                s_colCount = 0;
            }
        }

        // ═══════════════════════════════════════════════════════════════
        //  AIMBOT (Rage)
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Rage() {
            ImGui::PushID("page_rage");
            Col0Begin("page_rage");

            Section(Lang::T("section.main"));
            Toggle(Lang::T("label.enabled"), &HvH::Enabled);
            Toggle(Lang::T("label.silent"), &HvH::Silent, Lang::T("tooltip.smooth"));
            Toggle("Perfect Tap (Jump)", &HvH::SilentAim, "Убивает в прыжке с 1 выстрела");
            if (HvH::SilentAim) {
                SliderI("Tap Delay (ms)", &HvH::TapDelay, 20, 300);
            }
            Toggle(Lang::T("label.autofire"), &HvH::AutoFire);
            Toggle(Lang::T("label.autowall"), &HvH::AutoWall, Lang::T("tooltip.autowall"));
            SliderF(Lang::T("label.fov"), &HvH::Fov, 0.f, 180.f, "%.0f", Lang::T("tooltip.fov"));
            Keybind(Lang::T("label.aimkey"), &HvH::AimKey);

            Section(Lang::T("section.accuracy"));
            SliderF(Lang::T("label.hitchance"), &HvH::Hitchance, 0.f, 100.f, "%.0f%%",
                Lang::T("tooltip.hitchance"));
            SliderI(Lang::T("label.mindamage"), &HvH::MinDamage, 1, 130,
                Lang::T("tooltip.mindamage"));
            SliderF(Lang::T("label.headscale"), &HvH::HeadScale, 0.f, 1.f, "%.2f");
            SliderF(Lang::T("label.bodyscale"), &HvH::BodyScale, 0.f, 1.f, "%.2f");

            Col1Begin("page_rage");

            ImGui::PushID("rage_qs");
            Section("QUICK STOP");
            Toggle("Enable", &HvH::QuickStop);
            static const char* qsModesH[] = { "Off", "Full", "Slowwalk" };
            Dropdown("Mode", &HvH::QuickStopMode, qsModesH, 3);
            SliderI("Hold (ms)", &HvH::QuickStopHoldMs, 20, 300);
            ImGui::PopID();

            ImGui::PushID("rage_ds");
            Section("DELAY SHOT");
            Toggle("Enable", &HvH::DelayShot);
            SliderF("Delay (ms)", &HvH::DelayShotMs, 0.f, 200.f, "%.0f");
            Toggle("Extrapolate", &HvH::DelayShotExtrapolate);
            if (HvH::DelayShotExtrapolate)
                SliderI("Ticks", &HvH::DelayShotTicks, 0, 8);
            ImGui::PopID();

            ImGui::PushID("rage_as");
            Section("AUTO SCOPE");
            Toggle("Enable", &HvH::AutoScope);
            SliderF("Delay (ms)", &HvH::AutoScopeDelayMs, 0.f, 300.f, "%.0f");
            ImGui::PopID();

            Section(Lang::T("section.other"));
            static const char* histItems[] = { "Off", "Low", "Medium", "High" };
            Dropdown(Lang::T("label.history"), &HvH::HistoryMode, histItems, 4);
            Toggle(Lang::T("label.remove_recoil"), &HvH::RemoveRecoil);
            Toggle(Lang::T("label.remove_spread"), &HvH::RemoveSpread);
            Toggle(Lang::T("label.duckpeek"), &HvH::DuckPeekAssist);
            Toggle(Lang::T("label.quickpeek"), &HvH::QuickPeekAssist);
            Toggle(Lang::T("label.doubletap"), &HvH::DoubleTap);

            Section(Lang::T("section.hitbox"));
            Toggle(Lang::T("label.head"), &HvH::HitboxHead);
            Toggle(Lang::T("label.chest"), &HvH::HitboxChest);
            Toggle(Lang::T("label.stomach"), &HvH::HitboxStomach);
            Toggle(Lang::T("label.pelvis"), &HvH::HitboxPelvis);
            Toggle(Lang::T("label.arms"), &HvH::HitboxArms);
            Toggle(Lang::T("label.legs"), &HvH::HitboxLegs);

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  LEGIT
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Legit() {
            ImGui::PushID("page_legit");
            Col0Begin("page_legit");

            Section(Lang::T("section.main"));
            Toggle(Lang::T("label.enabled"), &Legit::Enabled);
            Toggle(Lang::T("label.autofire"), &Legit::AutoFire);
            Toggle("Silent Aim", &Legit::SilentAim, "Стреляет в цель без движения камеры");
            if (Legit::SilentAim) {
                SliderI("Tap Delay (ms)", &Legit::TapDelay, 20, 300);
            }
            Toggle(Lang::T("label.visible_check"), &Legit::VisibleCheck);
            Toggle(Lang::T("label.team_check"), &Legit::TeamCheck);
            Keybind(Lang::T("label.aimkey"), &Legit::AimKey);

            Section(Lang::T("section.fov"));
            SliderF(Lang::T("label.fov"), &Legit::Fov, 0.5f, 180.f, "%.1f",
                Lang::T("tooltip.fov"));
            Toggle(Lang::T("label.enabled"), &Legit::DrawFov);
            SliderF(Lang::T("label.opacity"), &Legit::FovCircleAlpha, 0.1f, 1.f, "%.2f");
            SliderF(Lang::T("label.thickness"), &Legit::FovCircleThickness, 0.5f, 4.f, "%.1f");

            Col1Begin("page_legit");

            Section(Lang::T("section.smoothing"));
            SliderF(Lang::T("label.smooth"), &Legit::Smooth, 1.f, 20.f, "%.2f",
                Lang::T("tooltip.smooth"));
            SliderF(Lang::T("label.humanize"), &Legit::Humanize, 0.f, 1.f, "%.2f",
                Lang::T("tooltip.humanize"));
            SliderF(Lang::T("label.reaction"), &Legit::ReactionTime, 0.f, 300.f, "%.0f");
            SliderF(Lang::T("label.rcs"), &Legit::RCS, 0.f, 1.f, "%.2f",
                Lang::T("tooltip.rcs"));

            ImGui::PushID("legit_qs");
            Section("QUICK STOP");
            Toggle("Enable QS", &Legit::QuickStop);
            static const char* qsModes[] = { "Off", "Full", "Legit", "Slowwalk" };
            Dropdown("Mode", &Legit::QuickStopMode, qsModes, 4,
                "Full = полная остановка, Legit = только назад, Slowwalk = медленно");
            SliderI("Hold (ms)", &Legit::QuickStopHoldMs, 20, 300);
            ImGui::PopID();

            ImGui::PushID("legit_ds");
            Section("DELAY SHOT");
            Toggle("Enable DS", &Legit::DelayShot);
            SliderF("Delay DS (ms)", &Legit::DelayShotMs, 0.f, 200.f, "%.0f",
                "Задержка перед выстрелом");
            Toggle("Extrapolate", &Legit::DelayShotExtrapolate,
                "Сдвиг позиции врага на N тиков");
            if (Legit::DelayShotExtrapolate)
                SliderI("Ticks", &Legit::DelayShotTicks, 0, 8);
            ImGui::PopID();

            ImGui::PushID("legit_as");
            Section("AUTO SCOPE");
            Toggle("Enable AS", &Legit::AutoScope, "Автоматический зум AWP/SSG");
            SliderF("Delay AS(ms)", &Legit::AutoScopeDelayMs, 0.f, 300.f, "%.0f");
            ImGui::PopID();

            Section(Lang::T("section.hitbox"));
            Toggle(Lang::T("label.head"), &Legit::HitboxHead);
            Toggle(Lang::T("label.chest"), &Legit::HitboxChest);
            Toggle(Lang::T("label.stomach"), &Legit::HitboxStomach);
            Toggle(Lang::T("label.pelvis"), &Legit::HitboxPelvis);

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  TRIGGER
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Trigger() {
            ImGui::PushID("page_trigger");
            Col0Begin("page_trigger");

            Section(Lang::T("section.main"));
            Toggle(Lang::T("label.triggerbot"), &Legit::Triggerbot);
            Keybind(Lang::T("label.trigger_key"), &Legit::TriggerKey);
            SliderF(Lang::T("label.trigger_delay"), &Legit::TriggerDelay, 0.f, 200.f, "%.0f");
            SliderF(Lang::T("label.trigger_fov"), &Legit::TriggerFov, 0.f, 20.f, "%.1f");

            Col1Begin("page_trigger");

            Section(Lang::T("section.checks"));
            Toggle(Lang::T("label.check_ammo"), &Legit::TriggerCheckAmmo);
            Toggle(Lang::T("label.check_wall"), &Legit::TriggerCheckWall);
            Toggle(Lang::T("label.hold_mode"), &Legit::TriggerHoldMode);

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  ANTI-AIM
        // ═══════════════════════════════════════════════════════════════
        inline void Page_AntiAim() {
            ImGui::PushID("page_aa");
            Col0Begin("page_aa");

            Section(Lang::T("section.master"));
            Toggle(Lang::T("label.enabled"), &AntiAim::Enabled);
            static const char* pitchItems[] = { "Disabled", "Down", "Up", "Fake Down", "Fake Up" };
            Dropdown(Lang::T("label.pitch"), &AntiAim::PitchMode, pitchItems, 5);
            static const char* yawItems[] = { "Local", "Backwards", "Left", "Right", "Spin" };
            Dropdown(Lang::T("label.yaw_base"), &AntiAim::YawBase, yawItems, 5);
            SliderF(Lang::T("label.yaw_add"), &AntiAim::YawAdd, -180.f, 180.f, "%.0f");

            Section(Lang::T("section.jitter"));
            Toggle(Lang::T("label.jitter"), &AntiAim::Jitter);
            SliderF(Lang::T("label.jitter_range"), &AntiAim::JitterRange, 0.f, 180.f, "%.0f");

            ImGui::PushID("aa_anim");
            Section("ANIM BREAK");
            Toggle("Enable AnimBreak", &AntiAim::AnimBreak,
                "Заморозить цикл ходьбы (client-side)");
            if (AntiAim::AnimBreak) {
                SliderF("Freeze Cycle", &AntiAim::AnimBreakCycle, 0.0f, 1.0f, "%.2f",
                    "0.00 = ноги вместе, 0.50 = ноги расставлены");
            }
            ImGui::TextWrapped(
                "AnimBreak работает только локально. Сервер пересчитывает "
                "анимацию из CUserCmd, поэтому другие игроки увидят обычную ходьбу. "
                "Для видимости у всех нужен packet spoofing (VAC risk).");
            ImGui::PopID();

            Col1Begin("page_aa");

            Section(Lang::T("section.desync"));
            Toggle(Lang::T("label.desync"), &AntiAim::Desync);
            SliderF(Lang::T("label.desync_amount"), &AntiAim::DesyncAmount, 0.f, 60.f, "%.1f");

            Section(Lang::T("section.fake_lag"));
            Toggle(Lang::T("label.fakelag"), &AntiAim::FakeLag);
            SliderF(Lang::T("label.fakelag_ticks"), &AntiAim::FakeLagAmount, 0.f, 16.f, "%.0f");

            Section(Lang::T("section.extra"));
            Toggle(Lang::T("label.hide_shots"), &AntiAim::HideShots);
            Toggle(Lang::T("label.on_use"), &AntiAim::OnUseOnly);
            Toggle(Lang::T("label.fake_duck"), &AntiAim::FakeDuck);
            Keybind(Lang::T("label.fake_duck"), &AntiAim::FakeDuckKey);

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  VISUALS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Visuals() {
            ImGui::PushID("page_visuals");
            Col0Begin("page_visuals");

            Section(Lang::T("section.master"));
            Toggle(Lang::T("label.esp_enabled"), &ESP::Enabled);
            Toggle(Lang::T("label.team_check"), &ESP::TeamCheck);
            Toggle(Lang::T("label.visible_only"), &ESP::VisibleOnly);
            Toggle(Lang::T("label.unlimited_dist"), &ESP::UnlimitedDistance,
                Lang::T("tooltip.unlimited_dist"));
            SliderF(Lang::T("label.max_dist"), &ESP::MaxDistance, 10.f, 5000.f, "%.0f m");

            Section(Lang::T("section.elements"));
            Toggle(Lang::T("label.box"), &ESP::Box, Lang::T("tooltip.box"));
            Toggle(Lang::T("label.health_bar"), &ESP::Health);
            Toggle(Lang::T("label.armor_bar"), &ESP::Armor);
            Toggle(Lang::T("label.name"), &ESP::Name);
            Toggle(Lang::T("label.weapon"), &ESP::Weapon);
            Toggle(Lang::T("label.ammo"), &ESP::Ammo);
            Toggle(Lang::T("label.distance"), &ESP::Distance);
            Toggle(Lang::T("label.head_dot"), &ESP::HeadDot);
            Toggle(Lang::T("label.state_icons"), &ESP::ShowStates);
            Toggle(Lang::T("label.team_logo"), &ESP::TeamLogo);
            Toggle(Lang::T("label.offscreen"), &ESP::OffscreenIndicator);

            Col1Begin("page_visuals");

            ImGui::PushID("vis_glow");
            Section("MODEL GLOW");
            Toggle(Lang::T("label.box_glow"), &ESP::Glow, Lang::T("tooltip.glow"));
            if (ESP::Glow) {
                static const char* gs[] = { "Outline", "Pulse", "Blinking" };
                Dropdown("Style", &ESP::GlowStyle, gs, 3);
                ColorRow("Color", ESP::GlowColor);
                SliderF("Brightness", &ESP::GlowBrightness, 0.1f, 3.f, "%.2f");
                SliderF(Lang::T("label.opacity"), &ESP::GlowAlpha, 0.f, 1.f, "%.2f");
                Toggle("Through Walls", &ESP::GlowThroughWalls);
                if (!ESP::GlowThroughWalls) {
                    SliderI("Range", &ESP::GlowRange, 200, 20000);
                    SliderI("Range Min", &ESP::GlowRangeMin, 0, 5000);
                }
                Toggle("Team Color", &ESP::GlowTeamColor);
                Toggle("Force All", &ESP::GlowForceAll);
                Toggle("On Visible", &ESP::GlowOnVisible);
                Toggle("On Occluded", &ESP::GlowOnOccluded);
                Toggle("Flash", &ESP::GlowFlash);
                if (ESP::GlowFlash || ESP::GlowStyle == 2) {
                    SliderF("Flash Speed", &ESP::GlowFlashSpeed, 0.2f, 10.f, "%.1f");
                    SliderF("Flash Min", &ESP::GlowFlashMin, 0.f, 1.f, "%.2f");
                }
            }
            ImGui::PopID();

            Section(Lang::T("section.presets"));
            if (Btn(Lang::T("btn.orange_preset"), ImVec2(-1, 22), BTN_SECONDARY)) {
                ESP::Glow = true; ESP::GlowStyle = 0;
                ESP::GlowColor[0] = 1.f; ESP::GlowColor[1] = 0.55f;
                ESP::GlowColor[2] = 0.2f; ESP::GlowColor[3] = 1.f;
                ESP::GlowBrightness = 2.2f; ESP::GlowThroughWalls = true;
            }
            if (Btn(Lang::T("btn.enemy_red"), ImVec2(-1, 22), BTN_SECONDARY)) {
                ESP::Glow = true; ESP::GlowStyle = 0;
                ESP::GlowColor[0] = 1.f; ESP::GlowColor[1] = 0.15f;
                ESP::GlowColor[2] = 0.15f; ESP::GlowColor[3] = 1.f;
                ESP::GlowBrightness = 2.f; ESP::GlowThroughWalls = true;
            }
            if (Btn(Lang::T("btn.team_colors"), ImVec2(-1, 22), BTN_SECONDARY)) {
                ESP::Glow = true; ESP::GlowStyle = 1;
                ESP::GlowTeamColor = true; ESP::GlowBrightness = 2.f;
                ESP::GlowThroughWalls = true;
            }
            if (Btn(Lang::T("btn.rainbow"), ImVec2(-1, 22), BTN_SECONDARY)) {
                ESP::Glow = true; ESP::GlowStyle = 1;
                ESP::GlowColor[0] = 0.5f; ESP::GlowColor[1] = 0.5f;
                ESP::GlowColor[2] = 1.f; ESP::GlowBrightness = 2.5f;
                ESP::GlowThroughWalls = true;
            }
            if (Btn(Lang::T("btn.disable_glow"), ImVec2(-1, 22), BTN_SECONDARY))
                ESP::Glow = false;

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  ESP BOX
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Box() {
            ImGui::PushID("page_box");
            Col0Begin("page_box");

            Section(Lang::T("section.master"));
            Toggle(Lang::T("label.box"), &ESP::Box);
            Toggle(Lang::T("label.split_team"), &ESP::BoxSplitByTeam);

            Section(Lang::T("section.style"));
            static const char* styles[] = {
                "Full", "Corners", "Rounded", "Filled", "Shadow",
                "3D", "Neon", "Dashed", "Outlined", "Modern"
            };
            Dropdown(Lang::T("label.box_style"), &ESP::BoxStyle, styles, 10);
            SliderF(Lang::T("label.thickness"), &ESP::BoxThickness, 0.5f, 5.f, "%.1f");
            SliderF(Lang::T("label.rounding"), &ESP::BoxRounding, 0.f, 16.f, "%.1f");
            SliderF(Lang::T("label.opacity"), &ESP::BoxAlpha, 0.f, 1.f, "%.2f");

            Section(Lang::T("section.fill"));
            Toggle(Lang::T("label.fill_box"), &ESP::BoxFill);
            if (ESP::BoxFill) {
                SliderF(Lang::T("label.fill_alpha"), &ESP::BoxFillAlpha, 0.f, 1.f, "%.2f");
                ColorRow(Lang::T("label.fill_color"), ESP::BoxFillColor);
                Toggle(Lang::T("label.gradient"), &ESP::BoxGradient);
            }

            Section(Lang::T("section.glow"));
            Toggle(Lang::T("label.box_glow"), &ESP::BoxGlow);
            if (ESP::BoxGlow) {
                SliderF(Lang::T("label.glow_int"), &ESP::BoxGlowIntensity, 0.f, 1.f, "%.2f");
                SliderF(Lang::T("label.glow_thick"), &ESP::BoxGlowThickness, 1.f, 12.f, "%.1f");
            }

            Col1Begin("page_box");

            Section(Lang::T("section.outline"));
            Toggle(Lang::T("label.box_outline"), &ESP::BoxOutline);
            if (ESP::BoxOutline) {
                SliderF(Lang::T("label.outline_thick"), &ESP::BoxOutlineThickness, 0.5f, 4.f, "%.1f");
                ColorRow(Lang::T("label.outline_color"), ESP::BoxOutlineColor);
            }

            Section("COLORS");
            ColorRow(Lang::T("label.box_color"), ESP::BoxColor);

            ImGui::PushID("box_team_colors");
            Section(Lang::T("section.team_colors"));
            ColorRow(Lang::T("label.name"), ESP::ColorEnemy);
            ColorRow(Lang::T("label.name"), ESP::ColorTeam);
            ImGui::PopID();

            Section(Lang::T("section.presets"));
            if (Btn(Lang::T("btn.orange_preset"), ImVec2(-1, 22), BTN_SECONDARY)) {
                ESP::Box = true; ESP::BoxStyle = 0; ESP::BoxThickness = 1.5f;
                ESP::BoxColor[0] = 1.f; ESP::BoxColor[1] = 0.55f;
                ESP::BoxColor[2] = 0.2f; ESP::BoxColor[3] = 1.f;
                ESP::BoxFill = false; ESP::BoxGlow = true;
                ESP::BoxGlowIntensity = 0.55f; ESP::BoxGlowThickness = 3.f;
            }
            if (Btn(Lang::T("btn.neon_preset"), ImVec2(-1, 22), BTN_SECONDARY)) {
                ESP::Box = true; ESP::BoxStyle = 6; ESP::BoxThickness = 1.8f;
                ESP::BoxColor[0] = 0.4f; ESP::BoxColor[1] = 1.f;
                ESP::BoxColor[2] = 0.9f; ESP::BoxColor[3] = 1.f;
                ESP::BoxFill = false; ESP::BoxGlow = true;
                ESP::BoxGlowIntensity = 0.85f; ESP::BoxGlowThickness = 6.f;
            }
            if (Btn(Lang::T("btn.minimal_preset"), ImVec2(-1, 22), BTN_SECONDARY)) {
                ESP::Box = true; ESP::BoxStyle = 8; ESP::BoxThickness = 1.5f;
                ESP::BoxColor[0] = 1.f; ESP::BoxColor[1] = 1.f;
                ESP::BoxColor[2] = 1.f; ESP::BoxColor[3] = 0.9f;
                ESP::BoxFill = false; ESP::BoxGlow = false;
                ESP::BoxOutline = true; ESP::BoxOutlineThickness = 1.f;
            }
            if (Btn(Lang::T("btn.fullneon_preset"), ImVec2(-1, 22), BTN_SECONDARY)) {
                ESP::Box = true; ESP::BoxStyle = 3; ESP::BoxThickness = 2.f;
                ESP::BoxFill = true; ESP::BoxFillAlpha = 0.35f;
                ESP::BoxGradient = true; ESP::BoxGlow = true;
                ESP::BoxGlowIntensity = 0.7f; ESP::BoxGlowThickness = 8.f;
            }

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  ESP INFO (health/armor/name/weapon/distance)
        // ═══════════════════════════════════════════════════════════════
        inline void Page_ESP_Info() {
            ImGui::PushID("page_espinfo");
            Col0Begin("page_espinfo");

            ImGui::PushID("esp_health");
            Section(Lang::T("section.health"));
            Toggle(Lang::T("label.health_bar"), &ESP::Health);
            SliderF(Lang::T("label.opacity"), &ESP::HealthAlpha, 0.f, 1.f, "%.2f");
            Toggle("Show Text", &ESP::HealthText);
            ColorRow(Lang::T("label.health_bar_color_full"), ESP::HealthColorFull);
            ColorRow(Lang::T("label.health_bar_color_low"), ESP::HealthColorLow);
            ImGui::PopID();

            ImGui::PushID("esp_armor");
            Section(Lang::T("section.armor"));
            Toggle(Lang::T("label.armor_bar"), &ESP::Armor);
            SliderF(Lang::T("label.opacity"), &ESP::ArmorAlpha, 0.f, 1.f, "%.2f");
            Toggle("Show Text", &ESP::ArmorText);
            ColorRow(Lang::T("label.armor_color"), ESP::ArmorColor);
            ImGui::PopID();

            Col1Begin("page_espinfo");

            ImGui::PushID("esp_name");
            Section(Lang::T("section.name"));
            Toggle(Lang::T("label.name"), &ESP::Name);
            SliderF(Lang::T("label.opacity"), &ESP::NameAlpha, 0.f, 1.f, "%.2f");
            Toggle("Name BG", &ESP::NameBg);
            ColorRow(Lang::T("label.name_color"), ESP::NameColor);
            ColorRow(Lang::T("label.bg_color"), ESP::NameBgColor);
            ImGui::PopID();

            ImGui::PushID("esp_weapon");
            Section(Lang::T("section.weapon"));
            Toggle(Lang::T("label.weapon"), &ESP::Weapon);
            SliderF(Lang::T("label.opacity"), &ESP::WeaponAlpha, 0.f, 1.f, "%.2f");
            Toggle("Weapon Icon", &ESP::WeaponIcon);
            ColorRow(Lang::T("label.weapon_color"), ESP::WeaponColor);
            ImGui::PopID();

            ImGui::PushID("esp_dist");
            Section(Lang::T("section.distance"));
            Toggle(Lang::T("label.distance"), &ESP::Distance);
            SliderF(Lang::T("label.opacity"), &ESP::DistanceAlpha, 0.f, 1.f, "%.2f");
            ColorRow(Lang::T("label.distance_color"), ESP::DistanceColor);
            ImGui::PopID();

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  CHAMS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Chams() {
            ImGui::PushID("page_chams");
            Col0Begin("page_chams");

            ImGui::PushID("chams_master");
            Section(Lang::T("section.master"));
            Toggle("Chams", &ESP::Chams, Lang::T("tooltip.chams"));
            static const char* cs[] = { "Flat", "Textured", "Ghost", "Latex", "Glass", "Glow" };
            Dropdown("Style", &ESP::ChamsStyle, cs, 6);
            Toggle("Visible", &ESP::ChamsVisible);
            Toggle("Occluded", &ESP::ChamsOccluded);
            Toggle("Ignore Z", &ESP::ChamsIgnoreZ);
            ImGui::PopID();

            Col1Begin("page_chams");

            Section("COLORS");
            ColorRow("Visible Color", ESP::ChamsColor);
            ColorRow("Occluded Color", ESP::ChamsOccludedColor);

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  SKELETON
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Skeleton() {
            ImGui::PushID("page_skeleton");
            Col0Begin("page_skeleton");

            ImGui::PushID("skel_master");
            Section(Lang::T("section.master"));
            Toggle("Skeleton", &ESP::Skeleton, Lang::T("tooltip.skeleton"));
            Toggle("For Teammates", &ESP::SkeletonTeam);
            Toggle("Show Names", &ESP::SkeletonName);
            static const char* ss[] = { "Lines", "Curves", "Flat" };
            Dropdown("Style", &ESP::SkeletonStyle, ss, 3);
            SliderF(Lang::T("label.thickness"), &ESP::SkeletonThickness, 0.5f, 4.f, "%.1f");
            SliderF(Lang::T("label.opacity"), &ESP::SkeletonAlpha, 0.f, 1.f, "%.2f");
            ImGui::PopID();

            Col1Begin("page_skeleton");

            Section("COLOR");
            ColorRow(Lang::T("label.skeleton_color"), ESP::SkeletonColor);

            ImGui::PushID("skel_glow");
            Section(Lang::T("section.glow"));
            Toggle("Enable Glow", &ESP::SkeletonGlowOn);
            SliderF(Lang::T("label.glow_int"), &ESP::SkeletonGlowIntensity, 0.f, 1.f, "%.2f");
            Toggle("Outline", &ESP::SkeletonOutline);
            ImGui::PopID();

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  STATUS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Status() {
            ImGui::PushID("page_status");
            Col0Begin("page_status");

            Section(Lang::T("section.master"));
            Toggle("Enable Statuses", &ESP::Statuses);

            Section(Lang::T("section.common"));
            Toggle("Flash", &ESP::StatusFlash);
            Toggle("Scoped", &ESP::StatusScoped);
            Toggle("Defusing", &ESP::StatusDefusing);
            Toggle("Reloading", &ESP::StatusReloading);
            Toggle("Defuse Kit", &ESP::StatusKit);
            Toggle("Bomb Carrier", &ESP::StatusBombCarrier);
            Toggle("Bomb Planted", &ESP::StatusBomb);

            Col1Begin("page_status");

            Section(Lang::T("section.extended"));
            Toggle("Money", &ESP::StatusMoney);
            Toggle("Armor", &ESP::StatusArmor);
            Toggle("Helmet", &ESP::StatusHelmet);
            Toggle("Ping", &ESP::StatusPing);
            Toggle("AFK", &ESP::StatusAfk);
            Toggle("Bot", &ESP::StatusBot);
            Toggle("Armor + Kit", &ESP::StatusAPK);

            Section("COLORS");
            ColorRow(Lang::T("label.bot_color"), ESP::BotColor);
            ColorRow(Lang::T("label.money_color"), ESP::MoneyColor);
            ColorRow(Lang::T("label.ping_color"), ESP::PingColor);

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  ARROWS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Arrows() {
            ImGui::PushID("page_arrows");
            Col0Begin("page_arrows");

            ImGui::PushID("arrows_master");
            Section(Lang::T("section.master"));
            Toggle(Lang::T("label.offscreen"), &ESP::Arrows);
            SliderF(Lang::T("label.arrow_size"), &ESP::ArrowSize, 6.f, 30.f, "%.0f");
            SliderF(Lang::T("label.arrow_offset"), &ESP::ArrowOffset, 10.f, 80.f, "%.0f");
            Toggle(Lang::T("label.show_dist"), &ESP::ArrowShowDistance);
            ImGui::PopID();

            Col1Begin("page_arrows");

            Section("COLOR");
            ColorRow(Lang::T("label.arrow_color"), ESP::ArrowColor);

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  ESP COLORS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_ESP_Colors() {
            ImGui::PushID("page_espcolors");
            Col0Begin("page_espcolors");

            Section("BOX");
            ColorRow(Lang::T("label.box_color"), ESP::BoxColor);
            ColorRow(Lang::T("label.fill_color"), ESP::BoxFillColor);
            ColorRow(Lang::T("label.box_glow"), ESP::BoxGlowColor);
            ColorRow(Lang::T("label.outline_color"), ESP::BoxOutlineColor);

            Section("BARS");
            ColorRow(Lang::T("label.health_bar_color_full"), ESP::HealthColorFull);
            ColorRow(Lang::T("label.health_bar_color_low"), ESP::HealthColorLow);
            ColorRow(Lang::T("label.armor_color"), ESP::ArmorColor);

            Col1Begin("page_espcolors");

            Section("TEXT");
            ColorRow(Lang::T("label.name_color"), ESP::NameColor);
            ColorRow(Lang::T("label.weapon_color"), ESP::WeaponColor);
            ColorRow(Lang::T("label.distance_color"), ESP::DistanceColor);
            ColorRow(Lang::T("label.head_dot_color"), ESP::HeadDotColor);

            ImGui::PushID("esp_col_team");
            Section(Lang::T("section.team_colors"));
            ColorRow(Lang::T("label.name"), ESP::ColorEnemy);
            ColorRow(Lang::T("label.name"), ESP::ColorTeam);
            ImGui::PopID();

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  WORLD
        // ═══════════════════════════════════════════════════════════════
        inline void Page_World() {
            ImGui::PushID("page_world");
            Col0Begin("page_world");

            Section(Lang::T("section.environment"));
            Toggle("Enable World", &World::Enabled);
            Toggle("Rain", &World::Rain);
            Toggle("Snow", &World::Snow);

            Section(Lang::T("section.fullbright"));
            Toggle("Enable Fullbright", &World::FullBright);
            if (World::FullBright)
                SliderF("Exposure", &World::FullBrightAmount, 0.5f, 15.f, "%.2f");

            Section(Lang::T("section.skybox"));
            Toggle("Custom Skybox", &World::SkyboxChanger);
            Toggle("Sky Tint", &World::SkyboxTint);
            if (World::SkyboxTint) ColorRow("Sky Tint Color", World::SkyboxTintColor);
            static const char* sk[] = {
                "Default","Baggage","Tibet","Train","Aztec",
                "Cloudy","Mirage","Nuke","Vertigo","Office"
            };
            Dropdown("Skybox Preset", &World::SkyboxSel, sk, 10);
            SliderF("Brightness", &World::SkyboxBrightness, 0.2f, 2.f, "%.2f");

            Col1Begin("page_world");

            Section(Lang::T("section.fog"));
            Toggle("Custom Fog", &World::CustomFog);
            if (World::CustomFog) {
                SliderF("Fog R", &World::FogR, 0.f, 1.f, "%.2f");
                SliderF("Fog G", &World::FogG, 0.f, 1.f, "%.2f");
                SliderF("Fog B", &World::FogB, 0.f, 1.f, "%.2f");
                Spacer(2);
                SliderF("Start", &World::FogStart, 0.f, 5000.f, "%.0f");
                SliderF("End", &World::FogEnd, 0.f, 10000.f, "%.0f");
                SliderF("Density", &World::FogDensity, 0.f, 2.f, "%.2f");
            }

            Section(Lang::T("section.presets"));
            if (Btn(Lang::T("btn.blue_fog"), ImVec2(-1, 22), BTN_SECONDARY)) {
                World::CustomFog = true;
                World::FogR = 0.4f; World::FogG = 0.6f; World::FogB = 1.f;
                World::FogDensity = 0.8f;
                World::FogStart = 100.f; World::FogEnd = 3000.f;
            }
            if (Btn(Lang::T("btn.red_blood"), ImVec2(-1, 22), BTN_SECONDARY)) {
                World::CustomFog = true;
                World::FogR = 0.8f; World::FogG = 0.1f; World::FogB = 0.1f;
                World::FogDensity = 0.6f;
                World::FogStart = 50.f; World::FogEnd = 2000.f;
            }
            if (Btn(Lang::T("btn.green_matrix"), ImVec2(-1, 22), BTN_SECONDARY)) {
                World::CustomFog = true;
                World::FogR = 0.1f; World::FogG = 0.9f; World::FogB = 0.3f;
                World::FogDensity = 0.7f;
                World::FogStart = 200.f; World::FogEnd = 4000.f;
            }
            if (Btn(Lang::T("btn.clear_fog"), ImVec2(-1, 22), BTN_SECONDARY))
                World::CustomFog = false;

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  REMOVALS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Removals() {
            ImGui::PushID("page_removals");
            Col0Begin("page_removals");

            Section("VISUAL REMOVALS");
            Toggle("No Flash", &World::NoFlash);
            Toggle("No Smoke", &World::NoSmoke);
            Toggle("No Decals", &World::NoDecals);
            Toggle("No Sky", &World::NoSky);

            Col1Begin("page_removals");

            Section("WEAPON");
            Toggle(Lang::T("label.no_recoil"), &World::NoRecoil);
            Toggle(Lang::T("label.no_spread"), &Misc::NoSpread);
            Toggle(Lang::T("label.instant_reload"), &Misc::InstantReload);
            Toggle(Lang::T("label.fast_switch"), &Misc::FastSwitch);

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  MOVEMENT
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Movement() {
            ImGui::PushID("page_movement");
            Col0Begin("page_movement");

            Section(Lang::T("section.movement"));
            Toggle(Lang::T("label.bunnyhop"), &Menu::Misc::BunnyHop);
            Toggle(Lang::T("label.pedal"), &Menu::Misc::PedalEnabled);
            if (Menu::Misc::PedalEnabled) {
                SliderF(Lang::T("label.pedalsmooth"), &Menu::Misc::PedalSmooth, 0.1f, 1.0f, "%.2f");
            }
            Toggle(Lang::T("label.autostrafe"), &Menu::Misc::AutoStrafe);
            Toggle(Lang::T("label.edgejump"), &Misc::EdgeJump);
            Keybind(Lang::T("label.edgejump_key"), &Misc::EdgeJumpKey);

            Col1Begin("page_movement");

            ImGui::PushID("move_nade");
            Section("NADE HELPER");
            Toggle(Lang::T("label.nade_helper"), &Misc::NadeHelper);
            Toggle(Lang::T("label.nade_active"), &Misc::NadeHelperActive);
            Toggle(Lang::T("label.nade_traj"), &Misc::NadeTrajectory);
            SliderF(Lang::T("label.nade_strength"), &Misc::NadeThrowStrength, 0.5f, 1.5f, "%.2f");
            SliderF(Lang::T("label.nade_radius"), &Misc::NadeMarkerRadius, 4.f, 30.f, "%.0f");
            Toggle(Lang::T("label.nade_only_held"), &Misc::NadeOnlyForHeld);
            ImGui::PopID();

            ColEnd();

            // ── AUTO PEEK v6 (full-width)
            ImGui::PushID("autopeek_v6");
            Section("AUTO PEEK v6");

            Toggle("Enable", &Misc::AutoPeek,
                "Возврат на позицию при отпускании клавиши");
            Keybind("Peek Key", &Misc::AutoPeekKey);

            // Статус
            {
                const char* st = AutoPeek::GetStateStr();
                ImU32 stCol = IM_COL32(178, 181, 190, 255);
                if (strcmp(st, "ARMED") == 0)     stCol = IM_COL32(100, 220, 100, 255);
                if (strcmp(st, "PEEKING") == 0)   stCol = IM_COL32(255, 220, 60, 255);
                if (strcmp(st, "RETURNING") == 0) stCol = IM_COL32(255, 160, 60, 255);
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(stCol),
                    "Status: %s", st);
            }

            Spacer(4);
            ImGui::Separator();
            Spacer(4);

            // Circle
            Toggle("Draw Circle", &Misc::AutoPeekDrawCircle,
                "3D объёмное кольцо на полу");
            if (Misc::AutoPeekDrawCircle) {
                SliderF("Radius", &Misc::AutoPeekCircleRadius, 8.f, 200.f, "%.0f",
                    "Радиус в юнитах (32 = ~0.8м)");
                SliderF("Alpha", &Misc::AutoPeekCircleAlpha, 0.f, 1.f, "%.2f");
                SliderF("Thickness", &Misc::AutoPeekCircleThickness, 0.5f, 8.f, "%.1f");
                ColorRow("Color", Misc::AutoPeekColor);
                Toggle("Glow", &Misc::AutoPeekGlow,
                    "Свечение вокруг кольца");
            }

            Spacer(4);
            ImGui::Separator();
            Spacer(4);

            // Speed
            SliderF("Return Speed", &Misc::AutoPeekSpeed, 150.f, 450.f, "%.0f u/s",
                "Скорость движения к peek-позиции");

            Toggle("OldOrigin Fallback", &Misc::AutoPeekOldOriginFallback,
                "Писать в m_vOldOrigin если m_vecVelocity не двигает");

            Spacer(4);

            // Presets
            Section("Presets");
            if (Btn("Subtle", ImVec2(120, 24), BTN_SECONDARY)) {
                Misc::AutoPeekCircleRadius = 40.f;
                Misc::AutoPeekCircleThickness = 1.5f;
                Misc::AutoPeekCircleAlpha = 0.7f;
                Misc::AutoPeekGlow = false;
                Misc::AutoPeekSpeed = 220.f;
            }
            ImGui::SameLine();
            if (Btn("Normal", ImVec2(120, 24), BTN_PRIMARY)) {
                Misc::AutoPeekCircleRadius = 60.f;
                Misc::AutoPeekCircleThickness = 2.5f;
                Misc::AutoPeekCircleAlpha = 0.9f;
                Misc::AutoPeekGlow = true;
                Misc::AutoPeekSpeed = 250.f;
            }
            ImGui::SameLine();
            if (Btn("Neon", ImVec2(120, 24), BTN_SECONDARY)) {
                Misc::AutoPeekCircleRadius = 80.f;
                Misc::AutoPeekCircleThickness = 3.5f;
                Misc::AutoPeekCircleAlpha = 1.f;
                Misc::AutoPeekGlow = true;
                Misc::AutoPeekSpeed = 350.f;
                Misc::AutoPeekColor[0] = 1.f;
                Misc::AutoPeekColor[1] = 0.55f;
                Misc::AutoPeekColor[2] = 0.2f;
                Misc::AutoPeekColor[3] = 1.f;
            }

            Spacer(4);

            if (Btn("Reset State", ImVec2(-1, 24), BTN_DANGER)) {
                AutoPeek::Reset();
            }

            ImGui::TextWrapped(
                "Пока держишь Peek Key - запоминается позиция. "
                "Идёшь в любую сторону. Отпускаешь - AutoPeek "
                "возвращает через m_vecVelocity.");

            ImGui::PopID();

            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  VIEW
        // ═══════════════════════════════════════════════════════════════
        inline void Page_View() {
            ImGui::PushID("page_view");
            Col0Begin("page_view");

            Section(Lang::T("section.camera"));
            SliderF(Lang::T("label.thirdperson"), &Misc::ThirdPersonDist, 0.f, 200.f, "%.0f");
            SliderF(Lang::T("label.thirdperson_h"), &Misc::ThirdPersonHeight, 0.f, 100.f, "%.0f");
            Keybind(Lang::T("label.thirdperson_key"), &Misc::ThirdPersonKey);
            SliderF(Lang::T("label.eye_fov"), &Misc::FieldOfView, 60.f, 140.f, "%.0f");

            Col1Begin("page_view");
            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  PHYSICS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Physics() {
            ImGui::PushID("page_physics");
            Col0Begin("page_physics");

            Section("WEAPON");
            Toggle(Lang::T("label.no_recoil"), &Misc::NoRecoil);
            SliderF(Lang::T("label.recoil_scale"), &Misc::RecoilScale, 0.f, 1.f, "%.2f");
            Toggle(Lang::T("label.no_spread"), &Misc::NoSpread);

            Col1Begin("page_physics");

            Section(Lang::T("section.speed"));
            Toggle(Lang::T("label.instant_reload"), &Misc::InstantReload);
            Toggle(Lang::T("label.fast_switch"), &Misc::FastSwitch);

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  SOUNDS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Sounds() {
            ImGui::PushID("page_sounds");
            Col0Begin("page_sounds");

            ImGui::PushID("snd_hit");
            Section(Lang::T("section.hitsound"));
            Toggle(Lang::T("label.hitsound"), &Misc::HitSound);
            static const char* h[] = { "Default","Metal","Flesh","Bell","Custom" };
            Dropdown("Sound", &Misc::HitSoundSel, h, 5);
            SliderF(Lang::T("label.hitsound_vol"), &Misc::HitSoundVolume, 0.f, 1.f, "%.2f");
            ImGui::PopID();

            ImGui::PushID("snd_kill");
            Section(Lang::T("section.kill_sound"));
            Toggle(Lang::T("label.kill_sound"), &Misc::KillEffect);
            static const char* s[] = { "1.wav","2.wav","3.wav","Custom" };
            Dropdown("Sound", &Misc::KillSoundSel, s, 4);
            if (Misc::KillSoundSel == 3) {
                Input("Custom path", Misc::KillSoundCustom, sizeof(Misc::KillSoundCustom), "sounds\\custom.wav");
            }
            ImGui::PopID();

            Col1Begin("page_sounds");

            Section("VOLUME / MISC");
            Toggle("Hit marker sound", &Misc::KillSound);
            ImGui::TextWrapped("Sound volumes are controlled by the game.");

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  CHAT
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Chat() {
            ImGui::PushID("page_chat");
            Col0Begin("page_chat");

            Section("CHAT SPAMMER");
            Toggle("Enable Spammer", &Misc::ChatSpammer);
            static const char* targets[] = { "All", "Team" };
            Dropdown("Target", &Misc::ChatTarget, targets, 2);
            SliderI("Delay (ms)", &Misc::ChatDelay, 700, 10000);
            Toggle("Random order", &Misc::ChatRandom);
            ImGui::TextColored(
                ImGui::ColorConvertU32ToFloat4(Col::F4(TEXT_SECONDARY)),
                "Messages (one per line):");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputTextMultiline("##chat_msgs",
                Misc::ChatMessages, sizeof(Misc::ChatMessages),
                ImVec2(-1, 200.f));

            ImGui::PushID("auto_ez");
            Section("AUTO-EZ");
            Toggle("Enable Auto-Ez", &Menu::Misc::AutoEz);
            if (Menu::Misc::AutoEz) {
                SliderI("Delay (ms)", &Menu::Misc::AutoEzDelay, 200, 3000);
                Toggle("Only Headshots", &Menu::Misc::AutoEzOnlyHeadshot);
                Toggle("Random Order", &Menu::Misc::AutoEzRandom);

                ImGui::SetNextItemWidth(-1);
                ImGui::InputText("##auto_ez_path",
                    Menu::Misc::AutoEzFilePath,
                    sizeof(Menu::Misc::AutoEzFilePath));

                if (ImGui::Button("Reload from JSON", ImVec2(-1, 26))) {
                    ::Misc::LoadAutoEzTemplates();
                }

                ImGui::TextWrapped(
                    "{ENEMY}, {ENEMY_HP}, {ENEMY_WEAPON},\n"
                    "{MY_HP}, {MY_NAME}, {WEAPON}, {HS}");
            }
            ImGui::PopID();

            ImGui::PushID("chat_nick");
            Section("NICKNAME");
            Toggle("Typewriter prefix", &Misc::NicknameTypewriter);
            if (Misc::NicknameTypewriter) {
                Input("Prefix", Misc::NicknamePrefix,
                    sizeof(Misc::NicknamePrefix), "[kroshik v2] ");
                SliderI("Speed (ms/char)", &Misc::NicknameTypeSpeedMs, 500, 3000);
                ImGui::TextWrapped("Prefix печатается как печатная машинка. "
                    "Минимум 500 мс - иначе кик за спам.");
            }

            Toggle("Random nickname", &Misc::RandomNickname);
            if (Misc::RandomNickname) {
                static const char* nickModes[] = {
                    "Own pool", "Server players", "Random letters"
                };
                Dropdown("Mode", &Misc::RandomNickMode, nickModes, 3);
                SliderI("Interval (ms)", &Misc::RandomNickIntervalMs, 500, 10000);
                ImGui::TextWrapped("Каждые N мс ник меняется. Виден только "
                    "локально + в исходящих net_SetConVar.");
            }

            if (Misc::NicknameTypewriter || Misc::RandomNickname) {
                ImGui::TextColored(
                    ImGui::ColorConvertU32ToFloat4(Col::F4(TEXT_SECONDARY)),
                    "NetName: %s",
                    NetName::IsInitialized() ? "OK" : "waiting for CNetChan...");
            }
            ImGui::PopID();

            Col1Begin("page_chat");

            Section("INFO");
            ImGui::TextWrapped("Each line will be sent as a separate message.");
            ImGui::TextWrapped("Use delay >= 1500ms to avoid kick.");

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  BOMB
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Bomb() {
            ImGui::PushID("page_bomb");
            Col0Begin("page_bomb");

            ImGui::PushID("bomb_hud");
            Section("BOMB HUD");
            Toggle("Enable Bomb HUD", &Misc::BombHud);
            if (Misc::BombHud) {
                SliderF("HUD Scale", &Misc::BombHudScale, 0.7f, 1.5f, "%.2f");
                SliderF("HUD X", &Misc::BombHudX, 0.f, 1920.f, "%.0f");
                SliderF("HUD Y", &Misc::BombHudY, 0.f, 1080.f, "%.0f");
                if (Btn("Reset HUD pos", ImVec2(-1, 22), BTN_SECONDARY)) {
                    Misc::BombHudX = 0.f;
                    Misc::BombHudY = 60.f;
                }
                ImGui::TextWrapped("You can also drag the HUD with LMB.");
            }
            ImGui::PopID();

            Col1Begin("page_bomb");

            Section("DEFUSE");
            Toggle("Last-tick defuse", &Misc::LastTickDefuse);
            SliderF("Defuse eps (s)", &Misc::LastTickDefuseEps, 0.01f, 0.20f, "%.2f");

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  SPECTATOR
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Spec() {
            ImGui::PushID("page_spec");
            Col0Begin("page_spec");

            ImGui::PushID("spec_list");
            Section(Lang::T("section.spectator"));
            Toggle(Lang::T("label.show_list"), &Misc::SpectatorList);
            Toggle(Lang::T("label.enemies_only"), &Misc::SpecListEnemiesOnly);
            SliderI(Lang::T("label.spec_width"), &Misc::SpecListWidth, 160, 400);
            SliderF(Lang::T("label.spec_reset"), &Misc::SpecListResetTimeout, 1.f, 30.f, "%.0f s");
            if (Btn(Lang::T("btn.reset_position"), ImVec2(-1, 22), BTN_SECONDARY)) {
                Misc::SpecListPosX = 0;
                Misc::SpecListPosY = 0;
            }
            ImGui::PopID();

            Col1Begin("page_spec");
            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  PROFILES
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Profiles() {
            ImGui::PushID("page_profiles");
            Col0Begin("page_profiles");

            ImGui::PushID("profiles_save");
            Section(Lang::T("section.save"));
            static char nn[64] = "";
            Input("Name", nn, sizeof(nn), "my_config");
            Spacer(6);
            if (Btn(Lang::T("btn.save_current"), ImVec2(-1, 26), BTN_PRIMARY)) {
                if (nn[0]) { Config::SaveAs(nn); nn[0] = 0; }
                else Config::SaveCurrent();
            }
            Spacer(4);
            if (Btn(Lang::T("btn.save_as"), ImVec2(-1, 26), BTN_SECONDARY)) {
                if (nn[0]) { Config::SaveAs(nn); nn[0] = 0; }
            }
            ImGui::PopID();

            ImGui::PushID("profiles_import");
            Section(Lang::T("section.import"));
            if (Btn(Lang::T("btn.export"), ImVec2(-1, 26), BTN_SECONDARY))
                Config::ExportToClipboard();
            Spacer(4);
            if (Btn(Lang::T("btn.import"), ImVec2(-1, 26), BTN_SECONDARY))
                Config::ImportFromClipboard();
            ImGui::PopID();

            Col1Begin("page_profiles");

            Section(Lang::T("section.autosave"));
            Toggle("On Exit", &Config::g_settings.autoSaveOnExit);
            Toggle("On Change", &Config::g_settings.autoSaveOnChange);
            Toggle("On Startup", &Config::g_settings.loadOnStartup);

            Section(Lang::T("section.danger"));
            static float ct = 0.f;
            bool armed = ct > 0.f;
            if (Btn(armed ? Lang::T("btn.confirm_unload") : Lang::T("btn.unload"),
                ImVec2(-1, 28), BTN_DANGER)) {
                if (armed) { Config::OnExit(); Unload::Unload(); }
                else ct = 3.f;
            }
            if (armed) {
                ct -= ImGui::GetIO().DeltaTime;
                ImGui::TextColored(Col::V4(COLOR_WARNING), "%.1fs", ct);
            }

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  BINDS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Binds() {
            ImGui::PushID("page_binds");
            Col0Begin("page_binds");

            Section(Lang::T("section.global"));
            Keybind("Menu Key", &Settings::MenuKey);
            Keybind("Panic Key", &Settings::PanicKey);

            Section("AIMBOT");
            Keybind("Legit Aim", &Legit::AimKey);
            Keybind("Trigger", &Legit::TriggerKey);
            Keybind("Fly Sniper", &Legit::FlySniperKey);
            Keybind("Rage Aim", &HvH::AimKey);
            Keybind("Auto Peek", &HvH::AutoPeekKey);

            Col1Begin("page_binds");

            Section(Lang::T("section.movement"));
            Keybind("Edge Jump", &Misc::EdgeJumpKey);
            Keybind("Third Person", &Misc::ThirdPersonKey);

            Section("DEFENSIVE");
            Keybind("Fake Duck", &AntiAim::FakeDuckKey);

            Section("SCRIPTS");
            Keybind("Reload Scripts", &Scripts::ReloadKey);

            Section("RESET");
            static bool s_confirmResetKb = false;
            static float s_confirmTimerKb = 0.f;

            if (s_confirmResetKb) {
                s_confirmTimerKb -= ImGui::GetIO().DeltaTime;
                if (s_confirmTimerKb <= 0.f) s_confirmResetKb = false;
            }

            const char* resetLabel = s_confirmResetKb
                ? "Click again to confirm"
                : "Reset Keybinds";

            if (Btn(resetLabel, ImVec2(-1, 30), BTN_DANGER)) {
                if (s_confirmResetKb) {
                    Menu::ResetAllKeybinds();
                    s_confirmResetKb = false;
                }
                else {
                    s_confirmResetKb = true;
                    s_confirmTimerKb = 3.f;
                }
            }

            if (s_confirmResetKb) {
                ImGui::TextColored(Col::V4(COLOR_WARNING),
                    "%.1fs to confirm", s_confirmTimerKb);
            }
            else {
                ImGui::TextColored(Col::V4(TEXT_MUTED),
                    "Reset all keybinds to defaults.");
            }

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  LAYOUT
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Layout() {
            ImGui::PushID("page_layout");
            Col0Begin("page_layout");

            Section(Lang::T("section.components"));
            Toggle(Lang::T("label.show_header"), &UI::showHeader);
            Toggle(Lang::T("label.show_footer"), &UI::showFooter);
            Toggle(Lang::T("label.animated_open"), &UI::animatedOpen);
            Toggle(Lang::T("label.show_preview"), &UI::showPreview);
            Toggle(Lang::T("label.compact_mode"), &UI::compactMode,
                Lang::T("tooltip.compact_mode"));

            Section(Lang::T("section.fonts"));
            SliderI(Lang::T("label.font_size"), &UI::fontSize, 11, 18);
            SliderF(Lang::T("label.content_fade"), &UI::contentFade, 0.08f, 0.6f, "%.2f s");

            Col1Begin("page_layout");

            Section(Lang::T("section.theme"));
            int themeIdx = (int)UI::theme;
            const char* themes[] = { "Carrot", "Cyan", "Purple", "Mono" };
            if (Dropdown(Lang::T("label.theme"), &themeIdx, themes, 4,
                Lang::T("tooltip.theme")))
            {
                UI::theme = (Style::Theme)themeIdx;
                Menu::ApplyStyle();
            }

            Section(Lang::T("label.stream_proof"));
            Toggle(Lang::T("label.stream_proof"), &Settings::StreamProof,
                Lang::T("tooltip.stream_proof"));

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  ANIMATIONS
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Animations() {
            ImGui::PushID("page_anim");
            Col0Begin("page_anim");

            Section(Lang::T("section.anim"));
            Toggle(Lang::T("label.anim_enabled"), &Anim::g_enabled);

            static const char* presets[] = {
                Lang::T("label.anim_off"),
                Lang::T("label.anim_slow"),
                Lang::T("label.anim_normal"),
                Lang::T("label.anim_fast"),
            };
            Dropdown(Lang::T("label.anim_preset"), &Anim::g_preset, presets, 4,
                Lang::T("tooltip.anim_preset"));

            Spacer(8);
            ImGui::TextColored(Col::V4(TEXT_SECONDARY),
                "Preset controls UI animation speed globally.");
            ImGui::TextColored(Col::V4(TEXT_MUTED),
                "Off = instant, Slow = cinematic,\nNormal = balanced, Fast = snappy.");

            Col1Begin("page_anim");

            Section("PREVIEW");
            float t = Menu::Anim::g_kit.time;
            float pulse = Anim::Pulse(t, 1.5f, 0.f, 1.f);
            float sine = 0.5f + 0.5f * sinf(t * 2.f);
            float ease = Anim::Ease::OutBack(fmodf(t, 1.5f) / 1.5f);

            ImGui::Text("Pulse:");
            ImGui::SameLine(); ImGui::ProgressBar(pulse, ImVec2(200, 6));
            ImGui::Text("Sine :");
            ImGui::SameLine(); ImGui::ProgressBar(sine, ImVec2(200, 6));
            ImGui::Text("Ease :");
            ImGui::SameLine(); ImGui::ProgressBar(ease, ImVec2(200, 6));

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  LANGUAGE
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Language() {
            ImGui::PushID("page_language");
            Col0Begin("page_language");

            Section(Lang::T("section.lang"));
            for (int i = 0; i < Lang::LANG_COUNT; ++i) {
                ImGui::PushID(1000 + i);
                ImVec2 p = ImGui::GetCursorScreenPos();
                bool sel = ((int)Lang::GetLanguage() == i);
                ImDrawList* dl = ImGui::GetWindowDrawList();

                ImGui::InvisibleButton("##lang", ImVec2(140, 44));
                bool clicked = ImGui::IsItemClicked();
                bool hovered = ImGui::IsItemHovered();

                ImU32 accent = ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_CheckMark]);
                ImU32 bg = sel
                    ? Col::A(accent, 50)
                    : (hovered ? IM_COL32(255, 255, 255, 12) : IM_COL32(255, 255, 255, 6));
                ImVec2 e(p.x + 140, p.y + 44);
                dl->AddRectFilled(p, e, bg, RADIUS_SMALL);
                dl->AddRect(p, e,
                    sel ? accent : Col::F4(BORDER_DEFAULT),
                    RADIUS_SMALL, 0, sel ? 1.5f : 1.f);

                Text(F_Medium(), FS_Body(),
                    ImVec2(p.x + 14, p.y + 8),
                    Col::F4(TEXT_PRIMARY), Lang::GetLanguageName((Lang::Language)i));
                Text(F_Body(), FS_Small(),
                    ImVec2(p.x + 14, p.y + 24),
                    Col::F4(TEXT_MUTED), Lang::GetLanguageCode((Lang::Language)i));

                if (clicked) {
                    Lang::SetLanguage((Lang::Language)i);
                    Settings::LanguageIndex = i;
                }
                ImGui::PopID();
            }

            Col1Begin("page_language");
            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  WATERMARK
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Watermark() {
            ImGui::PushID("page_watermark");
            Col0Begin("page_watermark");

            Section(Lang::T("section.master"));
            if (Toggle("Enable Watermark", &UI::wmEnabled))
                Watermark::SetEnabled(UI::wmEnabled);
            Toggle(Lang::T("label.stream_proof"), &Settings::StreamProof);

            Section(Lang::T("section.content"));
            Toggle(Lang::T("label.wm_avatar"), &UI::wmShowAvatar);
            Toggle(Lang::T("label.wm_name"), &UI::wmShowName);
            Toggle(Lang::T("label.wm_config"), &UI::wmShowConfig);
            Toggle(Lang::T("label.wm_time"), &UI::wmShowTime);
            Toggle(Lang::T("label.wm_uptime"), &UI::wmShowUptime);
            Toggle(Lang::T("label.wm_ping"), &UI::wmShowPing);
            Toggle(Lang::T("label.wm_server"), &UI::wmShowServer);
            Toggle(Lang::T("label.wm_fps"), &UI::wmShowFps);
            Toggle(Lang::T("label.wm_steamid"), &UI::wmShowSteamId);
            Toggle(Lang::T("label.wm_features"), &UI::wmShowFeatures);
            Toggle(Lang::T("label.wm_binds"), &UI::wmShowBinds);

            Col1Begin("page_watermark");

            Section(Lang::T("section.appearance"));
            SliderF(Lang::T("label.wm_scale"), &UI::wmScale, 0.6f, 1.8f, "%.2f");
            SliderI(Lang::T("label.wm_padding"), &UI::wmPadding, 4, 24);
            SliderI(Lang::T("label.wm_rounding"), &UI::wmRounding, 2, 16);
            Toggle(Lang::T("label.wm_gradient"), &UI::wmGradient);
            Toggle(Lang::T("label.wm_glow"), &UI::wmGlow);
            Toggle(Lang::T("label.wm_shimmer"), &UI::wmShimmer);

            Section(Lang::T("section.position"));
            static const char* anchors[] = { "Top-left","Top-right","Bottom-left","Bottom-right" };
            Dropdown(Lang::T("label.wm_anchor"), &UI::wmAnchor, anchors, 4);
            SliderF(Lang::T("label.wm_offset_x"), &UI::wmPosX, 0.f, 500.f, "%.0f");
            SliderF(Lang::T("label.wm_offset_y"), &UI::wmPosY, 0.f, 500.f, "%.0f");

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  CHANGELOG
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Changelog() {
            ImGui::PushID("page_changelog");
            ImGui::BeginChild("##changelog", ImVec2(0, 0),
                ImGuiChildFlags_None, ImGuiWindowFlags_None);

            static char s_filterTag[32] = "";

            Section(Lang::T("section.changelog"));

            // ── ALL кнопка
            {
                bool active = (s_filterTag[0] == 0);
                ImVec2 p = ImGui::GetCursorScreenPos();
                ImVec2 sz(60.f, 20.f);
                ImGui::PushID("tag_all");
                ImGui::InvisibleButton("##tag_all", sz);
                bool hov = ImGui::IsItemHovered();
                bool clk = ImGui::IsItemClicked();
                ImGui::PopID();
                if (clk) s_filterTag[0] = 0;

                ImDrawList* dl = ImGui::GetWindowDrawList();
                ImU32 accent = ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_CheckMark]);
                ImU32 bg = active
                    ? Col::A(accent, 60)
                    : (hov ? IM_COL32(255, 255, 255, 14) : IM_COL32(255, 255, 255, 6));
                dl->AddRectFilled(p, ImVec2(p.x + sz.x, p.y + sz.y), bg, RADIUS_SMALL);
                dl->AddRect(p, ImVec2(p.x + sz.x, p.y + sz.y),
                    active ? accent : Col::F4(BORDER_DEFAULT), RADIUS_SMALL, 0, 1.f);

                Text(F_Medium(), FS_Small(),
                    ImVec2(p.x + 10.f, p.y + 4.f),
                    active ? accent : Col::F4(TEXT_SECONDARY), "ALL");
                ImGui::SameLine(0, 4.f);
            }

            static std::vector<std::pair<std::string, Menu::Changelog::TagMeta>> s_uniqueTags;
            static bool s_tagsBuilt = false;
            if (!s_tagsBuilt) {
                s_tagsBuilt = true;
                std::unordered_map<std::string, bool> seen;
                for (auto& e : Menu::Changelog::Entries()) {
                    if (e.tag.empty()) continue;
                    if (seen[e.tag]) continue;
                    seen[e.tag] = true;
                    s_uniqueTags.push_back(std::make_pair(e.tag, e.meta));
                }
            }

            for (auto& pair : s_uniqueTags) {
                const std::string& key = pair.first;
                const Menu::Changelog::TagMeta& meta = pair.second;

                ImGui::PushID(key.c_str());
                bool active = (strcmp(s_filterTag, key.c_str()) == 0);

                ImVec2 p = ImGui::GetCursorScreenPos();
                const char* lbl = meta.label.empty() ? key.c_str() : meta.label.c_str();
                ImVec2 tsz = CalcText(F_Medium(), FS_Small(), lbl);
                ImVec2 sz(tsz.x + 20.f, 20.f);

                ImGui::InvisibleButton("##tag", sz);
                bool hov = ImGui::IsItemHovered();
                bool clk = ImGui::IsItemClicked();

                if (clk) {
                    if (active) s_filterTag[0] = 0;
                    else snprintf(s_filterTag, sizeof(s_filterTag), "%s", key.c_str());
                }

                ImDrawList* dl = ImGui::GetWindowDrawList();
                ImU32 tagCol = meta.valid ? meta.color : IM_COL32(178, 181, 190, 255);
                ImU32 bg = active
                    ? Col::A(tagCol, 70)
                    : (hov ? Col::A(tagCol, 30) : IM_COL32(255, 255, 255, 6));

                dl->AddRectFilled(p, ImVec2(p.x + sz.x, p.y + sz.y), bg, RADIUS_SMALL);
                dl->AddRect(p, ImVec2(p.x + sz.x, p.y + sz.y),
                    active ? tagCol : Col::A(tagCol, 100), RADIUS_SMALL, 0, 1.f);

                Text(F_Medium(), FS_Small(),
                    ImVec2(p.x + 10.f, p.y + 4.f),
                    active ? tagCol : Col::F4(TEXT_SECONDARY), lbl);

                ImGui::SameLine(0, 4.f);
                ImGui::PopID();
            }

            if (!s_uniqueTags.empty()) ImGui::NewLine();
            Spacer(6);

            auto& entries = Menu::Changelog::Entries();
            if (entries.empty()) {
                ImGui::TextColored(Col::V4(TEXT_MUTED),
                    Lang::T("changelog.empty"));
                ImGui::EndChild();
                ImGui::PopID();
                return;
            }

            int shown = 0;
            for (auto& e : entries) {
                if (s_filterTag[0] != 0 && e.tag != s_filterTag) continue;
                shown++;

                ImDrawList* dl = ImGui::GetWindowDrawList();
                ImVec2 p = ImGui::GetCursorScreenPos();
                float w = ImGui::GetContentRegionAvail().x;

                ImU32 tagCol = e.meta.valid ? e.meta.color : IM_COL32(178, 181, 190, 255);

                ImGui::PushStyleColor(ImGuiCol_Text, Col::V4(TEXT_MUTED));
                ImGui::TextUnformatted(e.date.c_str());
                ImGui::PopStyleColor();

                ImGui::SameLine();
                ImGui::PushStyleColor(ImGuiCol_Text, Col::V4(TEXT_SECONDARY));
                ImGui::Text("· v%s", e.version.c_str());
                ImGui::PopStyleColor();

                if (e.meta.valid) {
                    const char* lbl = e.meta.label.c_str();
                    ImVec2 tsz = CalcText(F_Semi(), FS_Small(), lbl);
                    float pw = tsz.x + 16.f;
                    float ph = 16.f;

                    ImVec2 tp(p.x + w - pw, p.y + 1.f);
                    ImVec2 tpmax(tp.x + pw, tp.y + ph);

                    for (int i = 3; i >= 1; --i) {
                        float k = (float)i / 3.f;
                        dl->AddRectFilled(
                            ImVec2(tp.x - i, tp.y - i),
                            ImVec2(tpmax.x + i, tpmax.y + i),
                            Col::A(tagCol, (int)((1.f - k) * 50)),
                            RADIUS_SMALL + i);
                    }

                    dl->AddRectFilled(tp, tpmax, Col::A(tagCol, 60), RADIUS_SMALL);
                    dl->AddRect(tp, tpmax, Col::A(tagCol, 220), RADIUS_SMALL, 0, 1.2f);

                    float iconSz = 10.f;
                    float iconX = tp.x + 6.f;
                    if (!e.meta.icon.empty()) {
                        Icons::IconDrawCenter(e.meta.icon.c_str(),
                            iconX + iconSz * 0.5f, tp.y + ph * 0.5f,
                            iconSz, tagCol);
                        iconX += iconSz + 4.f;
                    }

                    Text(F_Semi(), FS_Small(),
                        ImVec2(iconX, tp.y + (ph - FS_Small()) * 0.5f),
                        tagCol, lbl);
                }

                Spacer(2);
                ImGui::PushStyleColor(ImGuiCol_Text, Col::V4(TEXT_PRIMARY));
                if (Icons::SemiBold()) ImGui::PushFont(Icons::SemiBold());
                ImGui::TextUnformatted(e.title.c_str());
                if (Icons::SemiBold()) ImGui::PopFont();
                ImGui::PopStyleColor();

                {
                    ImVec2 sep = ImGui::GetCursorScreenPos();
                    dl->AddLine(
                        ImVec2(p.x, sep.y + 2.f),
                        ImVec2(p.x + w, sep.y + 2.f),
                        Col::A(tagCol, 60), 1.f);
                }
                Spacer(6);

                for (auto& ch : e.changes) {
                    const char* tag = "T";
                    ImU32 badgeCol = IM_COL32(178, 181, 190, 255);

                    if (ch.type == "feat") { badgeCol = IM_COL32(34, 197, 94, 255);  tag = "NEW"; }
                    else if (ch.type == "fix") { badgeCol = IM_COL32(239, 68, 68, 255);  tag = "FIX"; }
                    else if (ch.type == "remove") { badgeCol = IM_COL32(249, 115, 22, 255); tag = "DEL"; }
                    else { badgeCol = IM_COL32(59, 130, 246, 255); tag = "TWE"; }

                    ImVec2 bp = ImGui::GetCursorScreenPos();
                    ImVec2 bsz = CalcText(F_Semi(), FS_Small(), tag);
                    float bw = bsz.x + 10.f;
                    float bh = 14.f;

                    dl->AddRectFilled(bp, ImVec2(bp.x + bw, bp.y + bh),
                        Col::A(badgeCol, 50), RADIUS_SMALL);
                    dl->AddRect(bp, ImVec2(bp.x + bw, bp.y + bh),
                        Col::A(badgeCol, 180), RADIUS_SMALL, 0, 1.f);

                    Text(F_Semi(), FS_Small(),
                        ImVec2(bp.x + 5.f, bp.y + 1.f),
                        badgeCol, tag);

                    ImGui::Dummy(ImVec2(bw + 6.f, bh));
                    ImGui::SameLine();

                    ImGui::PushStyleColor(ImGuiCol_Text, Col::V4(TEXT_SECONDARY));
                    ImGui::TextWrapped("%s", ch.text.c_str());
                    ImGui::PopStyleColor();
                    Spacer(2);
                }

                Spacer(10);
                {
                    ImVec2 sep = ImGui::GetCursorScreenPos();
                    dl->AddLine(ImVec2(p.x, sep.y), ImVec2(p.x + w, sep.y),
                        Col::F4(BORDER_DEFAULT), 1.f);
                }
                Spacer(12);
            }

            if (shown == 0) {
                ImGui::TextColored(Col::V4(TEXT_MUTED),
                    Lang::T("changelog.tag_empty"));
            }

            ImGui::Dummy(ImVec2(0.f, 0.f));
            ImGui::EndChild();
            ImGui::PopID();
        }

        // ════════════════════════════════════════════════════════════════
        //  INFO / DEBUG
        // ═══════════════════════════════════════════════════════════════
        inline void Page_Info() {
            ImGui::PushID("page_info");
            Col0Begin("page_info");

            Section(Lang::T("section.build"));
            StatRow("Name", "KROSHIK v2",
                ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_CheckMark]));
            StatRow("Build", "2026-12-03", Col::F4(TEXT_PRIMARY));
            StatRow("Author", "Chmonya", Col::F4(TEXT_PRIMARY));
            StatRow("License", "private", Col::F4(TEXT_MUTED));

            Section("RUNTIME");
            char b[64];
            snprintf(b, sizeof(b), "%.1f", ImGui::GetIO().Framerate);
            StatRow("FPS", b, Col::F4(COLOR_SUCCESS));
            float ft = 1000.f / (ImGui::GetIO().Framerate > 1.f ? ImGui::GetIO().Framerate : 1.f);
            snprintf(b, sizeof(b), "%.2f ms", ft);
            StatRow("Frame Time", b, Col::F4(TEXT_PRIMARY));
            StatRow("UI Alpha", "1.00", Col::F4(TEXT_MUTED));

            Col1Begin("page_info");

            Section("ASSETS");
            ImGui::TextWrapped("Root: %s", Assets::RootDir());
            ImGui::TextWrapped("Config: %s", (Assets::RootDir() + "configs\\").c_str());
            ImGui::TextWrapped("Models: %s", (Assets::RootDir() + "models\\").c_str());
            ImGui::TextWrapped("Sounds: %s", (Assets::RootDir() + "sounds\\").c_str());
            ImGui::TextWrapped("RAG: %s", (Assets::RootDir() + "ai\\rag\\").c_str());

            Section("AI ENGINE");
            auto* chat = ::AI::GetChat();
            StatRow("Backend", "llama.cpp (local)", Col::F4(COLOR_SUCCESS));
            StatRow("Model", "qwen2.5-1.5b-instruct-q4_k_m.gguf", Col::F4(TEXT_MUTED));
            StatRow("Status", chat->IsRunning() ? "running" : "stopped",
                chat->IsRunning() ? Col::F4(COLOR_SUCCESS) : Col::F4(COLOR_DANGER));
            StatRow("Context", "4096 tokens", Col::F4(TEXT_MUTED));
            StatRow("Threads", "6 CPU", Col::F4(TEXT_MUTED));

            ColEnd();
            ImGui::PopID();
        }

        inline void Page_Debug() {
            ImGui::PushID("page_debug");
            Col0Begin("page_debug");

            Section(Lang::T("section.runtime"));
            char b[64];
            snprintf(b, sizeof(b), "%.1f", ImGui::GetIO().Framerate);
            StatRow("FPS", b, Col::F4(COLOR_SUCCESS));
            float ft = 1000.f / (ImGui::GetIO().Framerate > 1.f ? ImGui::GetIO().Framerate : 1.f);
            snprintf(b, sizeof(b), "%.2f ms", ft);
            StatRow("Frame Time", b,
                ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_CheckMark]));

            StatRow("Draw Calls", "n/a", Col::F4(TEXT_MUTED));
            StatRow("Vertices", "n/a", Col::F4(TEXT_MUTED));

            Col1Begin("page_debug");

            Section(Lang::T("section.state"));
            StatRow("ESP", ESP::Enabled ? "ON" : "OFF",
                ESP::Enabled ? Col::F4(COLOR_SUCCESS) : Col::F4(TEXT_MUTED));
            StatRow("Rage", HvH::Enabled ? "ON" : "OFF",
                HvH::Enabled ? Col::F4(COLOR_SUCCESS) : Col::F4(TEXT_MUTED));
            StatRow("Anim", Anim::g_enabled ? "ON" : "OFF",
                Anim::g_enabled ? Col::F4(COLOR_SUCCESS) : Col::F4(TEXT_MUTED));

            ColEnd();
            ImGui::PopID();
        }

        // ═══════════════════════════════════════════════════════════════
        //  DISPATCH
        // ═══════════════════════════════════════════════════════════════
        inline void Draw() {
            int page = Nav::GetPage();

            // A module flagged in MenuWip.h (page_X = BETA / WORK / SOON) is
            // replaced by the shared status page. Nothing else in the interface
            // changes, and the module's real page stays compiled and ready.
            if (Dev::Flagged(page)) {
                Page_DevStatus(page);
                return;
            }

            switch (page) {
            case Nav::PAGE_RAGE:         Page_Rage(); break;
            case Nav::PAGE_LEGIT:        Page_Legit(); break;
            case Nav::PAGE_TRIGGER:      Page_Trigger(); break;
            case Nav::PAGE_ANTIAIM:      Page_AntiAim(); break;

            case Nav::PAGE_VISUALS:      Page_Visuals(); break;
            case Nav::PAGE_ESP_BOX:      Page_Box(); break;
            case Nav::PAGE_ESP_INFO:     Page_ESP_Info(); break;
            case Nav::PAGE_ESP_CHAMS:    Page_Chams(); break;
            case Nav::PAGE_ESP_SKELETON: Page_Skeleton(); break;
            case Nav::PAGE_ESP_STATUS:   Page_Status(); break;
            case Nav::PAGE_ESP_ARROWS:   Page_Arrows(); break;
            case Nav::PAGE_ESP_COLORS:   Page_ESP_Colors(); break;
            case Nav::PAGE_WORLD:        Page_World(); break;
            case Nav::PAGE_REMOVALS:     Page_Removals(); break;

            case Nav::PAGE_MOVEMENT:     Page_Movement(); break;
            case Nav::PAGE_VIEW:         Page_View(); break;
            case Nav::PAGE_PHYSICS:      Page_Physics(); break;

            case Nav::PAGE_HUD:          Page_Sounds(); break;
            case Nav::PAGE_SOUNDS:       Page_Sounds(); break;
            case Nav::PAGE_CHAT:         Page_Chat(); break;
            case Nav::PAGE_BOMB:         Page_Bomb(); break;
            case Nav::PAGE_SPEC:         Page_Spec(); break;

            case Nav::PAGE_PROFILES:     Page_Profiles(); break;
            case Nav::PAGE_BINDS:        Page_Binds(); break;
            case Nav::PAGE_LAYOUT:       Page_Layout(); break;
            case Nav::PAGE_ANIMATIONS:   Page_Animations(); break;
            case Nav::PAGE_LANGUAGE:     Page_Language(); break;
            case Nav::PAGE_WATERMARK:    Page_Watermark(); break;
            case Nav::PAGE_CHANGELOG:    Page_Changelog(); break;

            case Nav::PAGE_AI_CHAT:       Menu::AI::Page_Chat(); break;
            case Nav::PAGE_AI_SETTINGS:   Menu::AI::Page_Settings(); break;
            case Nav::PAGE_AI_KNOWLEDGE:  Menu::AI::Page_Knowledge(); break;

            case Nav::PAGE_INFO:         Page_Info(); break;
            case Nav::PAGE_DEBUG:        Page_Debug(); break;

            // ─── HOME / EXTRA (v7) ───
            case Nav::PAGE_HOME:         Page_Home(); break;
            case Nav::PAGE_APPEARANCE:   Page_Appearance(); break;
            case Nav::PAGE_CREDITS:      Page_Credits(); break;

            default:
                ImGui::TextColored(Col::V4(TEXT_MUTED), "%s",
                    Lang::T("page.select"));
                break;
            }
        }

    } // namespace Pages
} // namespace Menu