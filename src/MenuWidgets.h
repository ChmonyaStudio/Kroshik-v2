// MenuWidgets.h — Kroshik v7 · Obsidian Atelier widget layer
// Every control is hand-drawn on the window draw list. Sliders expose a real
// numeric field next to the track (exact values, no dragging required), and
// every widget pushes a stable ID derived from its label *and* its bound
// variable so identical labels can never collide.
#pragma once
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuLang.h"
#include "MenuIcons.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <Windows.h>

#ifdef DrawText
#undef DrawText
#endif

namespace Menu {
    namespace W {

        using namespace Style;

        // ─────────────────────────────────────────────────────────────
        //  FONTS
        // ─────────────────────────────────────────────────────────────
        inline ImFont* F_Body() { return Icons::Body(); }
        inline ImFont* F_Medium() { return Icons::Medium(); }
        inline ImFont* F_Semi() { return Icons::SemiBold(); }
        inline ImFont* F_Small() { return Icons::Small(); }
        inline ImFont* F_Header() { return Icons::Header(); }
        inline ImFont* F_Title() { return Icons::Title(); }
        inline float   FS_Body() { return FONT_SIZE_BODY; }
        inline float   FS_Small() { return FONT_SIZE_SMALL; }
        inline float   FS_Header() { return FONT_SIZE_HEADER; }
        inline float   FS_Title() { return FONT_SIZE_TITLE; }

        // Live row height: the Appearance page drives density at runtime.
        inline float RowH() {
            float h = Style::g_rowHeight;
            return h > 16.f ? h : ROW_HEIGHT;
        }

        // ─────────────────────────────────────────────────────────────
        //  COLORS — every custom colour respects the global open fade
        // ─────────────────────────────────────────────────────────────
        namespace Col {
            inline ImU32 F4(const float c[4], float aMul = 1.f) {
                return ImGui::ColorConvertFloat4ToU32(
                    ImVec4(c[0], c[1], c[2], c[3] * aMul * Anim::g_alpha));
            }
            inline ImU32 A(ImU32 col, int a) {
                int aa = (int)(a * Anim::g_alpha);
                if (aa < 0) aa = 0;
                if (aa > 255) aa = 255;
                return (col & 0x00FFFFFF) | ((aa & 0xFF) << 24);
            }
            inline ImU32 A(ImU32 col, float a) { return A(col, (int)(a * 255.f)); }
            inline ImU32 AFade(ImU32 col) { return Anim::MulAlpha(col, Anim::g_alpha); }
            inline ImVec4 V4(const float c[4]) { return ImVec4(c[0], c[1], c[2], c[3]); }
            inline ImVec4 V4(const float c[4], float aMul) {
                return ImVec4(c[0], c[1], c[2], c[3] * aMul);
            }
            inline ImVec4 V4(ImU32 col) { return ImGui::ColorConvertU32ToFloat4(col); }
            inline ImU32 Accent() {
                return ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_CheckMark]);
            }
            inline ImU32 Accent2() {
                return ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_SliderGrabActive]);
            }
            inline ImU32 AccentSoft() { return A(Accent(), 46); }
            inline ImVec4 AccentV4(float aMul = 1.f) {
                ImVec4 c = ImGui::ColorConvertU32ToFloat4(Accent());
                c.w *= aMul;
                return c;
            }
        }

        // ─────────────────────────────────────────────────────────────
        //  TEXT
        // ─────────────────────────────────────────────────────────────
        inline ImVec2 CalcText(ImFont* f, float size, const char* txt) {
            if (!f || !txt) return ImVec2(0, 0);
            return f->CalcTextSizeA(size, FLT_MAX, 0.f, txt);
        }
        inline void Text(ImFont* f, float size, ImVec2 pos, ImU32 col, const char* txt) {
            if (!f || !txt) return;
            ImGui::GetWindowDrawList()->AddText(f, size, pos, col, txt);
        }
        inline void TextRight(ImFont* f, float size, float rightX, float y,
            ImU32 col, const char* txt) {
            ImVec2 sz = CalcText(f, size, txt);
            Text(f, size, ImVec2(rightX - sz.x, y), col, txt);
        }
        inline void TextCenter(ImFont* f, float size, float cx, float y,
            ImU32 col, const char* txt) {
            ImVec2 sz = CalcText(f, size, txt);
            Text(f, size, ImVec2(cx - sz.x * 0.5f, y), col, txt);
        }
        inline void Label(const char* txt, ImU32 col = 0) {
            ImGui::PushStyleColor(ImGuiCol_Text,
                Col::V4(col ? col : Col::F4(TEXT_MUTED)));
            ImGui::TextUnformatted(txt);
            ImGui::PopStyleColor();
        }

        // ─────────────────────────────────────────────────────────────
        //  SMALL PRIMITIVES
        // ─────────────────────────────────────────────────────────────
        inline void Spacer(float h) { ImGui::Dummy(ImVec2(0, h)); }

        inline void RowHover(ImVec2 p, float w, float h, float hv,
            float radius = RADIUS_ROW) {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            // Every row carries a soft chip surface, exactly like the reference:
            // a quiet plate at rest, a little brighter under the cursor.
            dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h),
                Col::F4(SURFACE_ROW, 1.f), radius);
            dl->AddRect(p, ImVec2(p.x + w, p.y + h),
                Col::A(IM_COL32(255, 255, 255, 255), (int)(6.f + hv * 12.f)),
                radius, 0, 1.f);
            if (hv > 0.001f) {
                dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h),
                    Col::A(IM_COL32(255, 255, 255, 255), (int)(hv * 9.f)),
                    radius);
            }
        }

        inline void SoftShadow(ImDrawList* dl, ImVec2 a, ImVec2 b, float rounding,
            float strength = 1.f, int layers = 6) {
            for (int i = layers; i >= 1; --i) {
                float k = (float)i / (float)layers;
                dl->AddRectFilled(
                    ImVec2(a.x - i, a.y - i + i * 0.35f),
                    ImVec2(b.x + i, b.y + i + i * 0.35f),
                    IM_COL32(0, 0, 0, (int)((1.f - k) * 22.f * strength * Anim::g_alpha)),
                    rounding + i);
            }
        }

        // Stable unique scope: explicit id wins, otherwise label + value
        // pointer. Two rows with the same caption but different variables are
        // therefore guaranteed to receive different ImGui IDs.
        inline void PushWidgetID(const char* label, const void* salt,
            const char* explicitId) {
            ImGui::PushID(explicitId ? explicitId : (label ? label : "##w"));
            if (salt) ImGui::PushID(salt);
        }
        inline void PopWidgetID(const void* salt) {
            if (salt) ImGui::PopID();
            ImGui::PopID();
        }

        // ─────────────────────────────────────────────────────────────
        //  CARD — elevated glass container with optional header
        // ─────────────────────────────────────────────────────────────
        inline float s_cardStartY = 0.f;
        inline float s_cardPadX = 0.f;

        inline void CardBegin(const char* id, float padX = PAD_CARD,
            const char* title = nullptr, const char* iconName = nullptr) {
            if (title) title = Menu::Lang::T(title);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padX, padX));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
            ImGui::BeginChild(id, ImVec2(0, 0),
                ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding,
                ImGuiWindowFlags_NoScrollbar);
            s_cardPadX = padX;

            ImVec2 wp = ImGui::GetWindowPos();
            ImVec2 ws = ImGui::GetWindowSize();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 wMax(wp.x + ws.x, wp.y + ws.y);

            SoftShadow(dl, wp, wMax, Anim::Clamp(Style::g_radiusCard, 0.f, 24.f), 0.45f, 4);
            const float R = Anim::Clamp(Style::g_radiusCard, 0.f, 24.f);
            dl->AddRectFilled(wp, wMax, Col::F4(SURFACE_CARD), R);
            dl->AddRectFilledMultiColor(
                ImVec2(wp.x + R, wp.y),
                ImVec2(wMax.x - R, wp.y + ws.y * 0.55f),
                Col::A(IM_COL32(255, 255, 255, 255), 8),
                Col::A(IM_COL32(255, 255, 255, 255), 8),
                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));
            dl->AddRect(wp, wMax, Col::F4(BORDER_DEFAULT), R, 0, 1.f);
            dl->AddLine(ImVec2(wp.x + R, wp.y + 1.f),
                ImVec2(wMax.x - R, wp.y + 1.f),
                Col::A(IM_COL32(255, 255, 255, 255), 14), 1.f);

            if (title) {
                ImU32 accent = Col::Accent();
                float y = wp.y + padX - 2.f;
                float x = wp.x + padX;
                if (iconName) {
                    dl->AddRectFilled(ImVec2(x, y - 1.f),
                        ImVec2(x + 18.f, y + 17.f), Col::A(accent, 24), 5.f);
                    Icons::IconDrawCenter(iconName, x + 9.f, y + 8.f, 12.f,
                        Col::A(accent, 235));
                    x += 26.f;
                }
                Text(F_Semi(), FS_Header(), ImVec2(x, y - 1.f),
                    Col::F4(TEXT_PRIMARY), title);
                ImGui::Dummy(ImVec2(0, 24.f));
            }
        }

        inline void CardEnd() {
            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();
            ImGui::Dummy(ImVec2(0, CARD_GAP));
        }

        // ─────────────────────────────────────────────────────────────
        //  SECTION — micro header with accent rule
        // ─────────────────────────────────────────────────────────────
        inline void Section(const char* label, const char* iconName = nullptr) {
            if (!label || !*label) return;
            label = Menu::Lang::T(label);
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            float fs = FS_Small();

            char up[128]; size_t n = strlen(label ? label : "");
            if (n > 127) n = 127;
            for (size_t i = 0; i < n; ++i)
                up[i] = (char)toupper((unsigned char)label[i]);
            up[n] = 0;

            ImGui::Dummy(ImVec2(w, 6.f));
            float x = p.x + 2.f;
            if (iconName) {
                Icons::IconDrawCenter(iconName, x + 6.f, p.y + 13.f, 11.f,
                    Col::A(Col::F4(TEXT_MUTED), 220));
                x += 17.f;
            }
            Text(F_Semi(), fs, ImVec2(x, p.y + 7.f),
                Col::A(Col::F4(TEXT_MUTED), 215), up);
            ImGui::Dummy(ImVec2(w, fs + 10.f));
        }

        // ─────────────────────────────────────────────────────────────
        //  TOGGLE — glass switch with glow + row hover
        // ─────────────────────────────────────────────────────────────
        inline bool Toggle(const char* label, bool* v, const char* tooltip = nullptr,
            const char* id = nullptr) {
            if (!v || !label) return false;
            label = Menu::Lang::T(label);
            if (tooltip) tooltip = Menu::Lang::T(tooltip);
            PushWidgetID(label, v, id);

            const float H = RowH();
            const float SW = 36.f;
            const float SH = 20.f;
            ImVec2 p = ImGui::GetCursorScreenPos();
            float rowW = ImGui::GetContentRegionAvail().x;

            ImGui::InvisibleButton("##tgl", ImVec2(rowW, H));
            bool pressed = ImGui::IsItemClicked();
            bool hovered = ImGui::IsItemHovered();
            if (pressed) *v = !*v;

            ImGuiID gid = ImGui::GetID("##tgl");
            float hv = Anim::HoverAnim(gid, hovered);
            float anim = Anim::StateAnim(gid, *v);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            RowHover(p, rowW, H, hv, RADIUS_ROW);

            float tx = p.x + rowW - SW - 9.f;
            float ty = p.y + (H - SH) * 0.5f;
            ImVec2 tmin(tx, ty), tmax(tx + SW, ty + SH);
            float rad = SH * 0.5f;

            ImU32 accent = Col::Accent();
            ImU32 accent2 = Col::Accent2();
            if (accent2 == 0) accent2 = accent;

            ImU32 bgOff = IM_COL32(38, 40, 48, 255);
            ImU32 bgOn = Anim::MixCol(accent, accent2, 0.35f);
            ImU32 bg = Anim::MixCol(bgOff, bgOn, Anim::Ease::OutCubic(anim));

            if (anim > 0.02f || hv > 0.02f) {
                float glow = anim * 0.55f + hv * 0.20f;
                dl->AddRectFilled(
                    ImVec2(tmin.x - 3.f, tmin.y - 3.f),
                    ImVec2(tmax.x + 3.f, tmax.y + 3.f),
                    Col::A(accent, (int)(glow * 40.f)),
                    rad + 3.f);
            }

            dl->AddRectFilled(tmin, tmax, bg, rad);
            dl->AddRectFilledMultiColor(
                ImVec2(tmin.x + rad, tmin.y + 1.f),
                ImVec2(tmax.x - rad, tmin.y + SH * 0.55f),
                Col::A(IM_COL32(255, 255, 255, 255), 18),
                Col::A(IM_COL32(255, 255, 255, 255), 18),
                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));
            dl->AddRect(tmin, tmax,
                Anim::MixCol(Col::A(IM_COL32(255, 255, 255, 255), 16),
                    Col::A(accent, 130), anim),
                rad, 0, 1.f);

            float cx = Anim::Lerp(tmin.x + rad, tmax.x - rad, Anim::Ease::OutCubic(anim));
            float cy = (tmin.y + tmax.y) * 0.5f;
            float kr = rad - 2.f;
            dl->AddCircleFilled(ImVec2(cx, cy + 1.f), kr + 1.f,
                IM_COL32(0, 0, 0, 70), 24);
            dl->AddCircleFilled(ImVec2(cx, cy), kr,
                IM_COL32(247, 248, 250, 255), 24);
            if (anim > 0.35f) {
                dl->AddCircleFilled(ImVec2(cx, cy), kr * 0.36f,
                    Col::A(accent, (int)(anim * 220)), 16);
            }

            ImU32 labelCol = Anim::MixCol(
                Col::A(Col::F4(TEXT_SECONDARY), 235),
                Col::F4(TEXT_PRIMARY), anim);
            ImFont* lf = (*v) ? F_Medium() : F_Body();
            Text(lf, FS_Body(),
                ImVec2(p.x + 10.f, p.y + (H - FS_Body()) * 0.5f),
                labelCol, label);

            if (tooltip && hovered) ImGui::SetTooltip("%s", tooltip);

            PopWidgetID(v);
            return pressed;
        }

        // ─────────────────────────────────────────────────────────────
        //  SLIDER — track + always-visible numeric field
        // ─────────────────────────────────────────────────────────────
        namespace Detail {
            inline int DecimalsFromFmt(const char* fmt) {
                if (!fmt) return 2;
                const char* dot = strchr(fmt, '.');
                if (dot && isdigit((unsigned char)dot[1])) {
                    int d = dot[1] - '0';
                    return d < 0 ? 0 : (d > 6 ? 6 : d);
                }
                return 0;
            }
            inline void DrawTrack(ImDrawList* dl, float x0, float x1, float y,
                float h, float t, float hv, ImU32 accent, ImU32 accent2) {
                float rad = h * 0.5f;
                dl->AddRectFilled(ImVec2(x0, y), ImVec2(x1, y + h),
                    IM_COL32(40, 43, 52, 255), rad);
                dl->AddRectFilled(ImVec2(x0, y), ImVec2(x1, y + 1.f),
                    IM_COL32(0, 0, 0, 45), rad);
                float fx = x0 + (x1 - x0) * t;
                if (fx > x0 + 0.5f) {
                    // Rounded solid fill: AddRectFilledMultiColor() has no
                    // rounding, so a gradient here would square off the ends.
                    dl->AddRectFilled(ImVec2(x0, y), ImVec2(fx, y + h),
                        Anim::MixCol(accent2, accent, 0.55f), rad);
                    dl->AddRectFilled(ImVec2(x0, y - 1.f),
                        ImVec2(fx, y + h + 1.f),
                        Col::A(accent, (int)(16.f + hv * 18.f)), rad + 1.f);
                }
                float hr = 4.6f + hv * 1.4f;
                dl->AddCircleFilled(ImVec2(fx, y + h * 0.5f + 1.f), hr + 2.f,
                    IM_COL32(0, 0, 0, 90), 24);
                dl->AddCircleFilled(ImVec2(fx, y + h * 0.5f), hr,
                    IM_COL32(248, 249, 251, 255), 24);
                dl->AddCircle(ImVec2(fx, y + h * 0.5f), hr + 0.5f,
                    Col::A(accent, (int)(40.f + hv * 180.f)), 24, 1.2f);
            }
        }

        inline bool SliderF(const char* label, float* v, float mn, float mx,
            const char* fmt = "%.2f", const char* tooltip = nullptr,
            const char* id = nullptr) {
            if (!v || mx <= mn || !label) return false;
            label = Menu::Lang::T(label);
            if (tooltip) tooltip = Menu::Lang::T(tooltip);
            PushWidgetID(label, v, id);

            const float H = RowH();
            const float inputW = 56.f;
            const float trackH = 5.f;

            ImVec2 p = ImGui::GetCursorScreenPos();
            float rowW = ImGui::GetContentRegionAvail().x;
            float fs = FS_Body();
            ImU32 accent = Col::Accent();
            ImU32 accent2 = Col::Accent2();
            if (accent2 == 0) accent2 = accent;

            // Whole-row hover plate. Manual hover test only: an InvisibleButton
            // here would steal the active id and block the track and the
            // numeric field underneath it.
            bool hovered = ImGui::IsWindowHovered() &&
                ImGui::IsMouseHoveringRect(p, ImVec2(p.x + rowW, p.y + H));
            ImGuiID gid = ImGui::GetID("##slider");
            float hv = Anim::HoverAnim(gid, hovered);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            RowHover(p, rowW, H, hv, RADIUS_ROW);

            Text(F_Body(), fs, ImVec2(p.x + 10.f, p.y + (H - fs) * 0.5f),
                Anim::MixCol(Col::F4(TEXT_SECONDARY), Col::F4(TEXT_PRIMARY), hv),
                label);

            // Numeric field — exact values are always one click away.
            ImGui::SetCursorScreenPos(
                ImVec2(p.x + rowW - inputW - 9.f, p.y + (H - 20.f) * 0.5f));
            ImGui::SetNextItemWidth(inputW);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 3));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Style::g_radiusFrame);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, Col::V4(SURFACE_INPUT, 0.85f));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Col::V4(SURFACE_INPUT_HOVER, 1.f));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Col::V4(SURFACE_INPUT_HOVER, 1.f));
            ImGui::PushStyleColor(ImGuiCol_Border, Col::V4(BORDER_DEFAULT));
            ImGui::PushStyleColor(ImGuiCol_Text, Col::V4(TEXT_PRIMARY));

            char inputFmt[16];
            snprintf(inputFmt, sizeof(inputFmt), "%%.%df",
                Detail::DecimalsFromFmt(fmt));
            bool edited = ImGui::InputFloat("##val", v, 0.f, 0.f, inputFmt,
                ImGuiInputTextFlags_CharsDecimal |
                ImGuiInputTextFlags_AutoSelectAll);
            ImGui::PopStyleColor(5);
            ImGui::PopStyleVar(3);
            if (edited) {
                if (*v < mn) *v = mn;
                if (*v > mx) *v = mx;
            }

            float tx0 = p.x + CalcText(F_Body(), fs, label).x + 22.f;
            float tx1 = p.x + rowW - inputW - 20.f;
            if (tx0 < p.x + 70.f) tx0 = p.x + 70.f;
            bool hasTrack = (tx1 - tx0) >= 28.f;

            float t01 = Anim::Clamp01((*v - mn) / (mx - mn));
            float shownT = Anim::Clamp01(Anim::ValueAnim(gid, t01, 2.2f));

            bool changed = false;
            if (hasTrack) {
                ImGui::SetCursorScreenPos(ImVec2(tx0, p.y));
                ImGui::InvisibleButton("##track", ImVec2(tx1 - tx0, H));
                bool thov = ImGui::IsItemHovered();
                bool active = ImGui::IsItemActive();
                ImGuiID tid = ImGui::GetID("##track");
                float thv = Anim::HoverAnim(tid, thov || active);

                if (active) {
                    ImVec2 m = ImGui::GetIO().MousePos;
                    float nt = Anim::Clamp01((m.x - tx0) / (tx1 - tx0));
                    if (ImGui::GetIO().KeyShift) {
                        float oldT = t01;
                        nt = oldT + (nt - oldT) * 0.18f;
                    }
                    float nv = mn + (mx - mn) * nt;
                    if (nv < mn) nv = mn;
                    if (nv > mx) nv = mx;
                    if (nv != *v) { *v = nv; changed = true; }
                    shownT = Anim::Clamp01((*v - mn) / (mx - mn));
                }

                Detail::DrawTrack(dl, tx0, tx1, p.y + (H - trackH) * 0.5f,
                    trackH, shownT, thv, accent, accent2);

                if (tooltip && thov && !active) ImGui::SetTooltip("%s", tooltip);
            }
            else if (tooltip && hovered) {
                ImGui::SetTooltip("%s", tooltip);
            }

            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + H + ROW_GAP));
            ImGui::Dummy(ImVec2(0.f, 0.f));   // commit the cursor move
            PopWidgetID(v);
            return changed || edited;
        }

        inline bool SliderI(const char* label, int* v, int mn, int mx,
            const char* tooltip = nullptr, const char* id = nullptr) {
            if (!v || mx <= mn || !label) return false;
            label = Menu::Lang::T(label);
            if (tooltip) tooltip = Menu::Lang::T(tooltip);
            PushWidgetID(label, v, id);

            const float H = RowH();
            const float inputW = 56.f;
            const float trackH = 5.f;

            ImVec2 p = ImGui::GetCursorScreenPos();
            float rowW = ImGui::GetContentRegionAvail().x;
            float fs = FS_Body();
            ImU32 accent = Col::Accent();
            ImU32 accent2 = Col::Accent2();
            if (accent2 == 0) accent2 = accent;

            bool hovered = ImGui::IsWindowHovered() &&
                ImGui::IsMouseHoveringRect(p, ImVec2(p.x + rowW, p.y + H));
            ImGuiID gid = ImGui::GetID("##slider_i");
            float hv = Anim::HoverAnim(gid, hovered);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            RowHover(p, rowW, H, hv, RADIUS_ROW);

            Text(F_Body(), fs, ImVec2(p.x + 10.f, p.y + (H - fs) * 0.5f),
                Anim::MixCol(Col::F4(TEXT_SECONDARY), Col::F4(TEXT_PRIMARY), hv),
                label);

            ImGui::SetCursorScreenPos(
                ImVec2(p.x + rowW - inputW - 9.f, p.y + (H - 20.f) * 0.5f));
            ImGui::SetNextItemWidth(inputW);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 3));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Style::g_radiusFrame);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, Col::V4(SURFACE_INPUT, 0.85f));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Col::V4(SURFACE_INPUT_HOVER, 1.f));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Col::V4(SURFACE_INPUT_HOVER, 1.f));
            ImGui::PushStyleColor(ImGuiCol_Border, Col::V4(BORDER_DEFAULT));
            ImGui::PushStyleColor(ImGuiCol_Text, Col::V4(TEXT_PRIMARY));
            bool edited = ImGui::InputInt("##val", v, 1, 10,
                ImGuiInputTextFlags_CharsDecimal |
                ImGuiInputTextFlags_AutoSelectAll);
            ImGui::PopStyleColor(5);
            ImGui::PopStyleVar(3);
            if (edited) {
                if (*v < mn) *v = mn;
                if (*v > mx) *v = mx;
            }

            float tx0 = p.x + CalcText(F_Body(), fs, label).x + 22.f;
            float tx1 = p.x + rowW - inputW - 20.f;
            if (tx0 < p.x + 70.f) tx0 = p.x + 70.f;
            bool hasTrack = (tx1 - tx0) >= 28.f;

            float t01 = Anim::Clamp01((float)(*v - mn) / (float)(mx - mn));
            float shownT = Anim::Clamp01(Anim::ValueAnim(gid, t01, 2.2f));

            bool changed = false;
            if (hasTrack) {
                ImGui::SetCursorScreenPos(ImVec2(tx0, p.y));
                ImGui::InvisibleButton("##track", ImVec2(tx1 - tx0, H));
                bool thov = ImGui::IsItemHovered();
                bool active = ImGui::IsItemActive();
                ImGuiID tid = ImGui::GetID("##track");
                float thv = Anim::HoverAnim(tid, thov || active);

                if (active) {
                    ImVec2 m = ImGui::GetIO().MousePos;
                    float nt = Anim::Clamp01((m.x - tx0) / (tx1 - tx0));
                    int nv = mn + (int)((mx - mn) * nt + 0.5f);
                    if (nv < mn) nv = mn;
                    if (nv > mx) nv = mx;
                    if (nv != *v) { *v = nv; changed = true; }
                    shownT = Anim::Clamp01((float)(*v - mn) / (float)(mx - mn));
                }

                Detail::DrawTrack(dl, tx0, tx1, p.y + (H - trackH) * 0.5f,
                    trackH, shownT, thv, accent, accent2);

                if (tooltip && thov && !active) ImGui::SetTooltip("%s", tooltip);
            }
            else if (tooltip && hovered) {
                ImGui::SetTooltip("%s", tooltip);
            }

            ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + H + ROW_GAP));
            ImGui::Dummy(ImVec2(0.f, 0.f));   // commit the cursor move
            PopWidgetID(v);
            return changed || edited;
        }

        // ─────────────────────────────────────────────────────────────
        //  DROPDOWN — glass pill + refined popup
        // ─────────────────────────────────────────────────────────────
        inline bool Dropdown(const char* label, int* v,
            const char* const items[], int count,
            const char* tooltip = nullptr, const char* id = nullptr) {
            if (!v || !items || count <= 0 || !label) return false;
            label = Menu::Lang::T(label);
            if (tooltip) tooltip = Menu::Lang::T(tooltip);
            if (count > 64) count = 64;

            const char* tr[64];
            for (int i = 0; i < count; ++i)
                tr[i] = Menu::Lang::T(items[i]);

            PushWidgetID(label, v, id);

            const float H = RowH();
            ImVec2 p = ImGui::GetCursorScreenPos();
            float rowW = ImGui::GetContentRegionAvail().x;

            float pillW = rowW * 0.48f;
            if (pillW < 96.f) pillW = 96.f;
            if (pillW > rowW - 78.f) pillW = rowW - 78.f;
            if (pillW < 64.f) pillW = 64.f;

            ImGui::InvisibleButton("##dd", ImVec2(rowW, H));
            bool clicked = ImGui::IsItemClicked();
            bool hovered = ImGui::IsItemHovered();
            ImGuiID gid = ImGui::GetID("##dd");
            bool popupOpen = ImGui::IsPopupOpen("##ddP");
            float hv = Anim::HoverAnim(gid, hovered || popupOpen);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            float fs = FS_Body();
            RowHover(p, rowW, H, hv, RADIUS_ROW);

            ImVec2 pillMin(p.x + rowW - pillW - 9.f,
                p.y + (H - 22.f) * 0.5f);
            ImVec2 pillMax(p.x + rowW - 9.f, pillMin.y + 22.f);

            ImU32 accent = Col::Accent();
            dl->AddRectFilled(pillMin, pillMax,
                Anim::MixCol(Col::A(IM_COL32(255, 255, 255, 255), 9),
                    Col::A(IM_COL32(255, 255, 255, 255), 17), hv), RADIUS_INPUT);
            dl->AddRect(pillMin, pillMax,
                Anim::MixCol(Col::F4(BORDER_DEFAULT), Col::A(accent, 120), hv),
                RADIUS_INPUT, 0, 1.f);

            Text(F_Body(), fs, ImVec2(p.x + 10.f, p.y + (H - fs) * 0.5f),
                Col::F4(TEXT_SECONDARY), label);

            const char* cur = (*v >= 0 && *v < count) ? tr[*v] : "--";
            ImVec2 vsz = CalcText(F_Medium(), fs, cur);
            float maxTextW = pillW - 34.f;
            char clipped[64];
            if (vsz.x > maxTextW) {
                snprintf(clipped, sizeof(clipped), "%.14s...", cur);
                cur = clipped;
                vsz = CalcText(F_Medium(), fs, cur);
            }
            float vx = pillMax.x - vsz.x - 24.f;
            Text(F_Medium(), fs, ImVec2(vx, p.y + (H - fs) * 0.5f),
                Col::F4(TEXT_PRIMARY), cur);

            Icons::IconDrawCenter("chevron-down",
                pillMax.x - 12.f, p.y + H * 0.5f, 11.f,
                Anim::MixCol(Col::F4(TEXT_MUTED), Col::A(accent, 255), hv));

            if (clicked) ImGui::OpenPopup("##ddP");

            float popupW = pillW;
            for (int i = 0; i < count; ++i) {
                float tw = CalcText(F_Body(), fs, tr[i]).x + 44.f;
                if (tw > popupW) popupW = tw;
            }
            if (popupW > 320.f) popupW = 320.f;

            ImGui::SetNextWindowSize(ImVec2(popupW, 0.f), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.98f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(5, 5));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, RADIUS_POPUP);
            ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, Col::V4(SURFACE_TOOLTIP, 1.f));
            ImGui::PushStyleColor(ImGuiCol_Border, Col::V4(BORDER_HOVER));

            bool changed = false;
            if (ImGui::BeginPopup("##ddP")) {
                for (int i = 0; i < count; ++i) {
                    bool sel = (i == *v);
                    ImGui::PushID(i);
                    ImVec2 ip = ImGui::GetCursorScreenPos();
                    float iw = ImGui::GetContentRegionAvail().x;
                    const float IH = 24.f;
                    ImGui::InvisibleButton("##it", ImVec2(iw, IH));
                    bool ihov = ImGui::IsItemHovered();
                    bool iclk = ImGui::IsItemClicked();
                    ImDrawList* idl = ImGui::GetWindowDrawList();

                    if (ihov || sel) {
                        ImU32 bg = sel ? Col::A(accent, 30)
                            : IM_COL32(255, 255, 255, 9);
                        idl->AddRectFilled(ip, ImVec2(ip.x + iw, ip.y + IH), bg, 6.f);
                    }
                    if (sel) {
                        Icons::IconDrawCenter("check",
                            ip.x + 15.f, ip.y + IH * 0.5f, 11.f, Col::A(accent, 255));
                    }
                    Text(sel ? F_Medium() : F_Body(), fs,
                        ImVec2(ip.x + 28.f, ip.y + (IH - fs) * 0.5f),
                        Col::F4(sel ? TEXT_PRIMARY : TEXT_SECONDARY), tr[i]);

                    if (iclk) {
                        if (*v != i) { *v = i; changed = true; }
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::PopID();
                }
                ImGui::EndPopup();
            }
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(3);

            if (tooltip && hovered && !popupOpen)
                ImGui::SetTooltip("%s", tooltip);

            PopWidgetID(v);
            return changed;
        }

        // ─────────────────────────────────────────────────────────────
        //  KEYBIND — polling pill, cancel with Esc, clear with RMB
        // ─────────────────────────────────────────────────────────────
        inline const char* KeyName(int vk) {
            switch (vk) {
            case 0: return "--";
            case VK_LBUTTON: return "M1"; case VK_RBUTTON: return "M2";
            case VK_MBUTTON: return "M3"; case VK_XBUTTON1: return "M4";
            case VK_XBUTTON2: return "M5"; case VK_SPACE: return "SPC";
            case VK_TAB: return "TAB"; case VK_LSHIFT: return "LSH";
            case VK_RSHIFT: return "RSH"; case VK_LCONTROL: return "LCT";
            case VK_RCONTROL: return "RCT"; case VK_LMENU: return "LAL";
            case VK_RMENU: return "RAL"; case VK_CAPITAL: return "CAP";
            case VK_SHIFT: return "SHF"; case VK_CONTROL: return "CTL";
            case VK_MENU: return "ALT";
            case VK_INSERT: return "INS"; case VK_DELETE: return "DEL";
            case VK_HOME: return "HOM"; case VK_END: return "END";
            case VK_PRIOR: return "PGU"; case VK_NEXT: return "PGD";
            case VK_RETURN: return "ENT"; case VK_BACK: return "BKS";
            case VK_ESCAPE: return "ESC";
            case VK_F1: return "F1"; case VK_F2: return "F2"; case VK_F3: return "F3";
            case VK_F4: return "F4"; case VK_F5: return "F5"; case VK_F6: return "F6";
            case VK_F7: return "F7"; case VK_F8: return "F8"; case VK_F9: return "F9";
            case VK_F10: return "F10"; case VK_F11: return "F11"; case VK_F12: return "F12";
            case VK_UP: return "UP"; case VK_DOWN: return "DN";
            case VK_LEFT: return "LF"; case VK_RIGHT: return "RT";
            default: return nullptr;
            }
        }

        inline bool Keybind(const char* label, int* key, const char* tooltip = nullptr,
            const char* id = nullptr) {
            if (!key || !label) return false;
            label = Menu::Lang::T(label);
            if (tooltip) tooltip = Menu::Lang::T(tooltip);
            PushWidgetID(label, key, id);

            const float H = RowH();
            ImVec2 p = ImGui::GetCursorScreenPos();
            float rowW = ImGui::GetContentRegionAvail().x;

            ImGui::InvisibleButton("##kb", ImVec2(rowW, H));
            bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
            bool rightClicked = ImGui::IsItemClicked(ImGuiMouseButton_Right);
            bool hovered = ImGui::IsItemHovered();
            ImGuiID gid = ImGui::GetID("##kb");
            float hv = Anim::HoverAnim(gid, hovered);

            static bool   s_waiting = false;
            static int* s_target = nullptr;
            static DWORD  s_waitStart = 0;
            static bool   s_changedFlag = false;

            if (s_waiting && (GetTickCount() - s_waitStart) > 6000) {
                s_waiting = false; s_target = nullptr;
            }

            bool isWaiting = s_waiting && s_target == key;

            ImDrawList* dl = ImGui::GetWindowDrawList();
            float fs = FS_Body();
            RowHover(p, rowW, H, hv, RADIUS_ROW);

            Text(F_Body(), fs, ImVec2(p.x + 10.f, p.y + (H - fs) * 0.5f),
                Col::F4(TEXT_SECONDARY), label);

            const float PILL_H = 20.f;
            const float PILL_PAD = 9.f;
            char kb[24];
            const char* kn = KeyName(*key);
            if (kn) snprintf(kb, sizeof(kb), "%s", kn);
            else if (*key >= 'A' && *key <= 'Z') snprintf(kb, sizeof(kb), "%c", *key);
            else if (*key >= '0' && *key <= '9') snprintf(kb, sizeof(kb), "%c", *key);
            else snprintf(kb, sizeof(kb), "0x%X", *key);

            const char* txt = isWaiting ? "PRESS KEY" : kb;
            ImVec2 tsz = CalcText(F_Medium(), FS_Small(), txt);
            float pw = tsz.x + PILL_PAD * 2.f;
            if (pw < 34.f) pw = 34.f;
            if (pw > rowW * 0.55f) pw = rowW * 0.55f;
            float ph = PILL_H;
            ImVec2 pmin(p.x + rowW - pw - 9.f, p.y + (H - ph) * 0.5f);
            ImVec2 pmax(p.x + rowW - 9.f, pmin.y + ph);

            float pulse = isWaiting ? Anim::Pulse(Anim::g_kit.time, 2.2f, 0.45f, 1.f) : 1.f;
            ImU32 accent = Col::Accent();

            ImU32 pillBg, pillBorder, keyCol;
            if (isWaiting) {
                pillBg = Col::A(accent, (int)((0.13f + pulse * 0.12f) * 255));
                pillBorder = Col::A(accent, (int)((0.45f + pulse * 0.5f) * 255));
                keyCol = Col::A(accent, 255);
            }
            else {
                pillBg = Anim::MixCol(IM_COL32(255, 255, 255, 9),
                    IM_COL32(255, 255, 255, 16), hv);
                pillBorder = Anim::MixCol(Col::F4(BORDER_DEFAULT),
                    Col::A(accent, 100), hv);
                keyCol = Col::F4(TEXT_PRIMARY);
            }

            dl->AddRectFilled(pmin, pmax, pillBg, 5.f);
            dl->AddRect(pmin, pmax, pillBorder, 5.f, 0, 1.f);
            Text(F_Medium(), FS_Small(),
                ImVec2(pmin.x + (pw - tsz.x) * 0.5f, pmin.y + (ph - FS_Small()) * 0.5f),
                keyCol, txt);

            if (clicked) {
                if (isWaiting) { s_waiting = false; s_target = nullptr; }
                else {
                    s_waiting = true; s_target = key;
                    s_waitStart = GetTickCount();
                    s_changedFlag = false;
                }
            }
            if (rightClicked && !isWaiting && *key != 0) {
                *key = 0;
                PopWidgetID(key);
                return true;
            }

            if (isWaiting && (GetTickCount() - s_waitStart) > 180) {
                if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
                    s_waiting = false; s_target = nullptr;
                }
                else {
                    for (int vk = 1; vk < 255; ++vk) {
                        if (vk == VK_ESCAPE) continue;
                        if (GetAsyncKeyState(vk) & 0x8000) {
                            *s_target = vk;
                            s_waiting = false; s_target = nullptr;
                            s_changedFlag = true;
                            break;
                        }
                    }
                }
            }

            if (tooltip && hovered && !isWaiting) ImGui::SetTooltip("%s", tooltip);
            if (isWaiting) ImGui::SetTooltip("Esc - cancel · RMB - clear");

            bool changed = s_changedFlag;
            s_changedFlag = false;
            PopWidgetID(key);
            return changed;
        }

        // ─────────────────────────────────────────────────────────────
        //  COLOR ROW — swatch, checkerboard + quick palette popup
        // ─────────────────────────────────────────────────────────────
        inline bool ColorRow(const char* label, float col[4], bool alpha = true,
            const char* tooltip = nullptr, const char* id = nullptr) {
            if (!col || !label) return false;
            label = Menu::Lang::T(label);
            if (tooltip) tooltip = Menu::Lang::T(tooltip);
            PushWidgetID(label, col, id);

            const float H = RowH();
            const float SW = 34.f, SH = 18.f;
            ImVec2 p = ImGui::GetCursorScreenPos();
            float rowW = ImGui::GetContentRegionAvail().x;

            ImGui::InvisibleButton("##cp", ImVec2(rowW, H));
            bool clicked = ImGui::IsItemClicked();
            bool hovered = ImGui::IsItemHovered();
            ImGuiID gid = ImGui::GetID("##cp");
            float hv = Anim::HoverAnim(gid, hovered);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            float fs = FS_Body();
            RowHover(p, rowW, H, hv, RADIUS_ROW);

            Text(F_Body(), fs, ImVec2(p.x + 10.f, p.y + (H - fs) * 0.5f),
                Col::F4(TEXT_SECONDARY), label);

            ImVec2 s0(p.x + rowW - SW - 9.f, p.y + (H - SH) * 0.5f);
            ImVec2 s1(s0.x + SW, s0.y + SH);

            if (hv > 0.01f) {
                dl->AddRectFilled(ImVec2(s0.x - 2, s0.y - 2), ImVec2(s1.x + 2, s1.y + 2),
                    Col::A(Col::Accent(), (int)(hv * 40)), 5.f);
            }

            dl->AddRectFilled(s0, s1, IM_COL32(40, 42, 50, 255), RADIUS_SMALL);
            if (alpha) {
                for (int y = 0; y < 9; ++y)
                    for (int x = 0; x < 17; ++x)
                        if ((x + y) & 1)
                            dl->AddRectFilled(
                                ImVec2(s0.x + x * 2, s0.y + y * 2),
                                ImVec2(s0.x + x * 2 + 2, s0.y + y * 2 + 2),
                                IM_COL32(78, 81, 92, 255));
            }
            ImU32 top = ImGui::ColorConvertFloat4ToU32(ImVec4(col[0], col[1], col[2], 1.f));
            ImU32 bot = ImGui::ColorConvertFloat4ToU32(
                ImVec4(col[0], col[1], col[2], alpha ? col[3] : 1.f));
            float midY = (s0.y + s1.y) * 0.5f;
            dl->AddRectFilled(s0, ImVec2(s1.x, midY), top,
                RADIUS_SMALL, ImDrawFlags_RoundCornersTop);
            dl->AddRectFilled(ImVec2(s0.x, midY), s1, bot,
                RADIUS_SMALL, ImDrawFlags_RoundCornersBottom);
            dl->AddRect(s0, s1,
                Anim::MixCol(Col::A(IM_COL32(255, 255, 255, 255), 30),
                    Col::A(IM_COL32(255, 255, 255, 255), 90), hv),
                RADIUS_SMALL, 0, 1.f);

            if (clicked) ImGui::OpenPopup("##cpP");

            ImGui::SetNextWindowSize(ImVec2(262.f, 0.f), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.98f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, RADIUS_POPUP);
            ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, Col::V4(SURFACE_TOOLTIP, 1.f));
            ImGui::PushStyleColor(ImGuiCol_Border, Col::V4(BORDER_HOVER));

            bool changed = false;
            if (ImGui::BeginPopup("##cpP")) {
                ImGui::TextUnformatted(label);
                ImGui::Spacing();

                static const float presets[][3] = {
                    { 1.00f, 0.48f, 0.10f }, { 1.00f, 0.30f, 0.30f },
                    { 0.30f, 0.90f, 0.55f }, { 0.30f, 0.75f, 1.00f },
                    { 0.70f, 0.42f, 1.00f }, { 1.00f, 1.00f, 1.00f },
                };
                ImDrawList* pdl = ImGui::GetWindowDrawList();
                for (int i = 0; i < 6; ++i) {
                    ImGui::PushID(100 + i);
                    ImVec2 ip = ImGui::GetCursorScreenPos();
                    const float S = 18.f;
                    ImGui::InvisibleButton("##sw", ImVec2(S, S));
                    bool sh = ImGui::IsItemHovered();
                    if (ImGui::IsItemClicked()) {
                        col[0] = presets[i][0];
                        col[1] = presets[i][1];
                        col[2] = presets[i][2];
                        if (alpha && col[3] < 0.05f) col[3] = 1.f;
                        changed = true;
                    }
                    pdl->AddRectFilled(ip, ImVec2(ip.x + S, ip.y + S),
                        ImGui::ColorConvertFloat4ToU32(ImVec4(
                            presets[i][0], presets[i][1], presets[i][2], 1.f)), 4.f);
                    pdl->AddRect(ip, ImVec2(ip.x + S, ip.y + S),
                        IM_COL32(255, 255, 255, sh ? 110 : 30), 4.f, 0, 1.f);
                    ImGui::PopID();
                    if (i < 5) ImGui::SameLine(0, 4.f);
                }

                ImGui::Spacing();
                ImGuiColorEditFlags fl = ImGuiColorEditFlags_AlphaBar |
                    ImGuiColorEditFlags_AlphaPreviewHalf |
                    ImGuiColorEditFlags_PickerHueBar |
                    ImGuiColorEditFlags_NoSidePreview |
                    ImGuiColorEditFlags_NoInputs |
                    ImGuiColorEditFlags_NoLabel;
                if (!alpha) fl = (ImGuiColorEditFlags)(fl & ~ImGuiColorEditFlags_AlphaBar);
                ImGui::SetNextItemWidth(242.f);
                changed |= ImGui::ColorPicker4("##pick", col, fl);
                ImGui::EndPopup();
            }
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(3);

            if (tooltip && hovered && !ImGui::IsPopupOpen("##cpP"))
                ImGui::SetTooltip("%s", tooltip);

            PopWidgetID(col);
            return changed;
        }

        // ─────────────────────────────────────────────────────────────
        //  BUTTONS
        // ─────────────────────────────────────────────────────────────
        enum BtnStyle { BTN_PRIMARY, BTN_SECONDARY, BTN_DANGER, BTN_GHOST };

        inline bool Btn(const char* label, ImVec2 size = ImVec2(0, 26),
            BtnStyle style = BTN_SECONDARY, const char* icon = nullptr,
            const char* id = nullptr) {
            if (label) label = Menu::Lang::T(label);
            PushWidgetID(label, nullptr, id);
            ImVec2 p = ImGui::GetCursorScreenPos();
            float avail = ImGui::GetContentRegionAvail().x;
            if (size.x < 0.f || size.x <= 0.f) size.x = avail;
            if (size.y <= 0.f) size.y = 26.f;
            ImVec2 e(p.x + size.x, p.y + size.y);

            bool pressed = ImGui::InvisibleButton("##b", size);
            bool hovered = ImGui::IsItemHovered();
            bool held = ImGui::IsItemActive();
            ImGuiID gid = ImGui::GetID("##b");
            float hv = Anim::HoverAnim(gid, hovered);
            float pv = Anim::StateAnim(gid ^ 0xAB, held);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImU32 accent = Col::Accent();
            ImU32 accent2 = Col::Accent2();
            if (accent2 == 0) accent2 = accent;

            float pressOff = pv * 1.0f;
            p.y += pressOff; e.y += pressOff;

            ImU32 bg = 0, bd = 0, textCol = 0;
            bool glow = false;
            switch (style) {
            case BTN_PRIMARY:
                bg = Anim::MixCol(accent, Anim::MixCol(accent2, IM_COL32_WHITE, 0.18f), hv);
                textCol = IM_COL32(20, 18, 16, 255);
                glow = true;
                break;
            case BTN_DANGER:
                bg = Anim::MixCol(IM_COL32(70, 23, 26, 225),
                    IM_COL32(106, 30, 34, 240), hv);
                bd = Col::A(IM_COL32(240, 96, 96, 255), (int)((0.30f + hv * 0.45f) * 255));
                textCol = IM_COL32(255, 130, 130, 255);
                break;
            case BTN_GHOST:
                bg = Anim::MixCol(IM_COL32(255, 255, 255, 0),
                    IM_COL32(255, 255, 255, 9), hv);
                textCol = Anim::MixCol(Col::F4(TEXT_SECONDARY), Col::F4(TEXT_PRIMARY), hv);
                break;
            default:
                bg = Anim::MixCol(IM_COL32(255, 255, 255, 9),
                    IM_COL32(255, 255, 255, 17), hv);
                bd = Col::A(IM_COL32(255, 255, 255, 255), (int)((0.07f + hv * 0.09f) * 255));
                textCol = Col::F4(TEXT_PRIMARY);
                break;
            }

            if (glow && (hv > 0.01f || pv > 0.01f)) {
                dl->AddRectFilled(ImVec2(p.x - 1, p.y - 1), ImVec2(e.x + 1, e.y + 1),
                    Col::A(accent, (int)((hv * 0.22f + pv * 0.1f) * 255)),
                    RADIUS_BUTTON + 1.f);
            }

            dl->AddRectFilled(p, e, bg, RADIUS_BUTTON);
            if (bd) dl->AddRect(p, e, bd, RADIUS_BUTTON, 0, 1.f);
            if (style == BTN_PRIMARY) {
                dl->AddRectFilledMultiColor(
                    ImVec2(p.x + RADIUS_BUTTON, p.y + 1.f),
                    ImVec2(e.x - RADIUS_BUTTON, p.y + size.y * 0.5f),
                    Col::A(IM_COL32(255, 255, 255, 255), 34),
                    Col::A(IM_COL32(255, 255, 255, 255), 34),
                    IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));
            }
            if (pv > 0.01f)
                dl->AddRectFilled(p, e, IM_COL32(0, 0, 0, (int)(pv * 45)), RADIUS_BUTTON);

            ImVec2 ts = CalcText(F_Medium(), FS_Body(), label);
            float textX = p.x + (size.x - ts.x) * 0.5f;
            if (icon) {
                float total = ts.x + 18.f;
                textX = p.x + (size.x - total) * 0.5f;
                Icons::IconDrawCenter(icon, textX + 6.f, p.y + size.y * 0.5f,
                    13.f, textCol);
                textX += 18.f;
            }
            Text(F_Medium(), FS_Body(),
                ImVec2(textX, p.y + (size.y - ts.y) * 0.5f), textCol, label);

            PopWidgetID(nullptr);
            return pressed;
        }

        inline bool IconBtn(const char* id, const char* iconName, float size = 24.f,
            const char* tooltip = nullptr, bool danger = false) {
            if (tooltip) tooltip = Menu::Lang::T(tooltip);
            ImGui::PushID(id);
            ImVec2 p = ImGui::GetCursorScreenPos();
            ImVec2 e(p.x + size, p.y + size);
            bool pressed = ImGui::InvisibleButton("##ib", ImVec2(size, size));
            bool hovered = ImGui::IsItemHovered();
            ImGuiID gid = ImGui::GetID("##ib");
            float hv = Anim::HoverAnim(gid, hovered);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImU32 accent = danger ? IM_COL32(240, 96, 96, 255) : Col::Accent();

            if (hv > 0.01f) {
                dl->AddRectFilled(ImVec2(p.x - 1, p.y - 1), ImVec2(e.x + 1, e.y + 1),
                    Col::A(accent, (int)(hv * 34)), 6.f);
            }

            ImU32 iconCol = Anim::MixCol(
                danger ? IM_COL32(210, 120, 120, 255) : IM_COL32(192, 196, 208, 255),
                danger ? IM_COL32(255, 120, 120, 255) : Col::A(accent, 255), hv);

            float iconSize = size * 0.52f;
            Icons::IconDrawCenter(iconName, p.x + size * 0.5f, p.y + size * 0.5f,
                iconSize, iconCol);

            if (tooltip && hovered) ImGui::SetTooltip("%s", tooltip);

            ImGui::PopID();
            return pressed;
        }

        // ─────────────────────────────────────────────────────────────
        //  TILE — icon tile button used by the home page
        // ─────────────────────────────────────────────────────────────
        inline bool Tile(const char* id, const char* iconName, const char* title,
            const char* subtitle, ImVec2 size, bool active = false) {
            if (title) title = Menu::Lang::T(title);
            if (subtitle) subtitle = Menu::Lang::T(subtitle);
            ImGui::PushID(id);
            ImVec2 p = ImGui::GetCursorScreenPos();
            ImVec2 e(p.x + size.x, p.y + size.y);
            bool pressed = ImGui::InvisibleButton("##tile", size);
            bool hovered = ImGui::IsItemHovered();
            ImGuiID gid = ImGui::GetID("##tile");
            float hv = Anim::HoverAnim(gid, hovered);
            float av = Anim::StateAnim(gid ^ 0x71, active);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImU32 accent = Col::Accent();
            ImU32 bg = Anim::MixCol(
                Anim::MixCol(Col::F4(SURFACE_CARD), Col::F4(SURFACE_CARD_HOVER), hv),
                Col::A(accent, 30), av);
            dl->AddRectFilled(p, e, bg, RadCard());
            dl->AddRect(p, e,
                Anim::MixCol(Col::F4(BORDER_DEFAULT), Col::A(accent, 150), hv * 0.7f + av),
                RadCard(), 0, 1.f);
            dl->AddRectFilledMultiColor(
                ImVec2(p.x + RadCard(), p.y),
                ImVec2(e.x - RadCard(), p.y + size.y * 0.6f),
                Col::A(accent, (int)(6.f + hv * 10.f + av * 10.f)),
                IM_COL32(255, 255, 255, 0),
                IM_COL32(255, 255, 255, 0),
                IM_COL32(255, 255, 255, 0));

            ImVec2 ip(p.x + 12.f, p.y + 12.f);
            dl->AddRectFilled(ip, ImVec2(ip.x + 26.f, ip.y + 26.f),
                Col::A(accent, (int)(26.f + hv * 26.f)), 8.f);
            Icons::IconDrawCenter(iconName, ip.x + 13.f, ip.y + 13.f, 15.f,
                Col::A(accent, 245));
            Text(F_Semi(), FS_Body(), ImVec2(ip.x + 34.f, p.y + 14.f),
                Col::F4(TEXT_PRIMARY), title);
            if (subtitle)
                Text(F_Body(), FS_Small(), ImVec2(ip.x, p.y + 44.f),
                    Col::F4(TEXT_MUTED), subtitle);

            ImGui::PopID();
            return pressed;
        }

        // ─────────────────────────────────────────────────────────────
        //  DIVIDER / STAT ROW / INPUT / CHIPS
        // ─────────────────────────────────────────────────────────────
        inline void Divider() {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            dl->AddLine(p, ImVec2(p.x + w, p.y),
                IM_COL32(255, 255, 255, 9), 1.f);
            ImGui::Dummy(ImVec2(w, 4));
        }

        inline void StatRow(const char* label, const char* value, ImU32 col) {
            if (label) label = Menu::Lang::T(label);
            ImVec2 p = ImGui::GetCursorScreenPos();
            float rowW = ImGui::GetContentRegionAvail().x;
            const float H = RowH();
            RowHover(p, rowW, H, 0.f, RADIUS_ROW);
            Text(F_Body(), FS_Body(),
                ImVec2(p.x + 10.f, p.y + (H - FS_Body()) * 0.5f),
                Col::F4(TEXT_SECONDARY), label);
            ImVec2 vsz = CalcText(F_Medium(), FS_Body(), value);
            Text(F_Medium(), FS_Body(),
                ImVec2(p.x + rowW - vsz.x - 10.f, p.y + (H - FS_Body()) * 0.5f),
                col, value);
            ImGui::Dummy(ImVec2(rowW, H));
        }

        inline bool Input(const char* label, char* buf, size_t sz,
            const char* placeholder = nullptr, const char* id = nullptr) {
            if (label) label = Menu::Lang::T(label);
            if (placeholder) placeholder = Menu::Lang::T(placeholder);
            PushWidgetID(label, buf, id);
            ImGui::TextColored(Col::V4(TEXT_SECONDARY), "%s", label);
            ImGui::SetNextItemWidth(-1);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(9, 6));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Style::g_radiusFrame);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, Col::V4(SURFACE_INPUT));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Col::V4(SURFACE_INPUT_HOVER));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Col::V4(SURFACE_INPUT_HOVER));
            ImGui::PushStyleColor(ImGuiCol_Border, Col::V4(BORDER_DEFAULT));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
            bool ch = ImGui::InputTextWithHint("##i",
                placeholder ? placeholder : "", buf, sz);
            ImGui::PopStyleVar(3);
            ImGui::PopStyleColor(4);
            PopWidgetID(buf);
            return ch;
        }

        inline void ChipAt(ImVec2 pos, const char* text, ImU32 col, bool filled = false) {
            if (text) text = Menu::Lang::T(text);
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 tsz = CalcText(F_Medium(), FS_Small(), text);
            float w = tsz.x + 14.f;
            float h = 17.f;
            ImU32 bg = filled ? Col::A(col, 34) : Col::A(IM_COL32(255, 255, 255, 255), 8);
            dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, 4.f);
            if (filled) dl->AddRect(pos, ImVec2(pos.x + w, pos.y + h),
                Col::A(col, 90), 4.f, 0, 1.f);
            Text(F_Medium(), FS_Small(),
                ImVec2(pos.x + 7.f, pos.y + (h - FS_Small()) * 0.5f),
                filled ? col : Col::F4(TEXT_SECONDARY), text);
        }

        inline void Chip(const char* text, ImU32 col, bool filled = false) {
            ImVec2 p = ImGui::GetCursorScreenPos();
            ImVec2 tsz = CalcText(F_Medium(), FS_Small(), text);
            float w = tsz.x + 14.f;
            ChipAt(p, text, col, filled);
            ImGui::Dummy(ImVec2(w, 17.f));
        }

        // Thin progress bar drawn in-place (does not create an item).
        inline void ProgressBar01(float t, float h = 6.f, ImU32 col = 0,
            float rounding = 3.f) {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            t = Anim::Clamp01(t);
            ImU32 accent = col ? col : Col::Accent();
            dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h),
                IM_COL32(28, 30, 37, 255), rounding);
            if (t > 0.001f) {
                dl->AddRectFilled(p, ImVec2(p.x + w * t, p.y + h),
                    accent, rounding);
            }
            ImGui::Dummy(ImVec2(w, h));
        }

        inline void Tag(const char* text, ImU32 col) {
            if (text) text = Menu::Lang::T(text);
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            ImVec2 tsz = CalcText(F_Semi(), FS_Small(), text);
            float w = tsz.x + 16.f;
            float h = 18.f;
            dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), Col::A(col, 28), 5.f);
            dl->AddRect(p, ImVec2(p.x + w, p.y + h), Col::A(col, 85), 5.f, 0, 1.f);
            Text(F_Semi(), FS_Small(), ImVec2(p.x + 8.f, p.y + (h - FS_Small()) * 0.5f),
                col, text);
            ImGui::Dummy(ImVec2(w, h));
        }

    } // namespace W
} // namespace Menu
