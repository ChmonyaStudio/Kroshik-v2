// MenuPreview.h — Kroshik v5 · Aurora live preview
// Purely a local visual demo: no game data is read, no game function is called.
#pragma once
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuWidgets.h"
#include "MenuIcons.h"
#include "IconsLucide.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "MeshPreview.h"
#include "StlPreview.h"
#include "Menu.h"
#include <cmath>

namespace Menu {
    namespace Preview {

        using namespace Style;
        using namespace W;

        // ═══════════════════════════════════════════════════════════════
        //  Fallback mannequin — stylised, lit from the accent side
        // ═══════════════════════════════════════════════════════════════
        static void DrawFallbackMannequin(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax) {
            float H = bmax.y - bmin.y;
            ImVec2 cc((bmin.x + bmax.x) * 0.5f, (bmin.y + bmax.y) * 0.5f);
            float s = H / 200.f;
            auto S = [&](float v) { return v * s; };

            ImU32 accent = Col::Accent();
            ImU32 skin = IM_COL32(206, 164, 132, 255);
            ImU32 cloth = IM_COL32(56, 63, 76, 255);
            ImU32 clothLit = IM_COL32(75, 84, 100, 255);
            ImU32 vest = IM_COL32(44, 50, 61, 255);
            ImU32 boot = IM_COL32(29, 30, 35, 255);
            ImU32 outline = IM_COL32(0, 0, 0, 90);

            // legs
            ImVec2 hipL(cc.x - S(9), cc.y + S(14));
            ImVec2 hipR(cc.x + S(9), cc.y + S(14));
            ImVec2 footL(cc.x - S(12), cc.y + S(82));
            ImVec2 footR(cc.x + S(12), cc.y + S(82));
            dl->AddLine(hipL, footL, outline, S(19));
            dl->AddLine(hipR, footR, outline, S(19));
            dl->AddLine(hipL, footL, cloth, S(15));
            dl->AddLine(hipR, footR, cloth, S(15));
            dl->AddLine(ImVec2(hipL.x - S(2), hipL.y), ImVec2(footL.x - S(2), footL.y),
                clothLit, S(3));
            dl->AddRectFilled(ImVec2(footL.x - S(8), footL.y - S(3)),
                ImVec2(footL.x + S(8), footL.y + S(8)), boot, S(3));
            dl->AddRectFilled(ImVec2(footR.x - S(8), footR.y - S(3)),
                ImVec2(footR.x + S(8), footR.y + S(8)), boot, S(3));

            // torso
            ImVec2 t0(cc.x - S(23), bmin.y + S(41));
            ImVec2 t1(cc.x + S(23), cc.y + S(19));
            dl->AddRectFilled(t0, t1, outline, S(8));
            dl->AddRectFilled(ImVec2(t0.x + S(2), t0.y + S(2)),
                ImVec2(t1.x - S(2), t1.y - S(2)), cloth, S(6));
            dl->AddRectFilled(ImVec2(t0.x + S(2), t0.y + S(2)),
                ImVec2(t1.x - S(2), t0.y + S(31)), vest, S(6));
            // accent rim light on the left shoulder
            dl->AddRectFilled(ImVec2(t0.x + S(2), t0.y + S(3)),
                ImVec2(t0.x + S(4), t0.y + S(28)), Col::A(accent, 150), S(1));
            // chest strap
            dl->AddLine(ImVec2(t0.x + S(5), t0.y + S(7)),
                ImVec2(t1.x - S(6), t1.y - S(9)), IM_COL32(30, 34, 42, 255), S(2.5f));

            // arms
            ImVec2 shL(cc.x - S(23), bmin.y + S(51));
            ImVec2 shR(cc.x + S(23), bmin.y + S(51));
            ImVec2 hdL(cc.x - S(31), cc.y + S(26));
            ImVec2 hdR(cc.x + S(31), cc.y + S(26));
            dl->AddLine(shL, hdL, outline, S(15));
            dl->AddLine(shR, hdR, outline, S(15));
            dl->AddLine(shL, hdL, cloth, S(11));
            dl->AddLine(shR, hdR, cloth, S(11));
            dl->AddCircleFilled(hdL, S(5.5f), skin, 14);
            dl->AddCircleFilled(hdR, S(5.5f), skin, 14);

            // neck + head
            dl->AddRectFilled(ImVec2(cc.x - S(6), bmin.y + S(32)),
                ImVec2(cc.x + S(6), bmin.y + S(43)), skin, S(2));
            ImVec2 headC(cc.x, bmin.y + S(21));
            float headR = S(15);
            dl->AddCircleFilled(headC, headR + S(2), outline, 28);
            dl->AddCircleFilled(headC, headR, skin, 28);
            dl->AddCircleFilled(ImVec2(headC.x - headR * 0.25f, headC.y - headR * 0.2f),
                headR * 0.72f, IM_COL32(224, 184, 152, 255), 24);
            // helmet / headset
            dl->PathClear();
            for (int i = 0; i < 14; ++i) {
                float a = 3.14159265f * (float)i / 13.f;
                dl->PathLineTo(ImVec2(headC.x - cosf(a) * headR,
                    headC.y - sinf(a) * headR * 0.95f));
            }
            dl->PathFillConvex(IM_COL32(34, 37, 44, 255));
            dl->AddLine(ImVec2(headC.x - headR * 0.85f, headC.y + headR * 0.1f),
                ImVec2(headC.x - headR * 0.55f, headC.y + headR * 0.65f),
                Col::A(accent, 210), S(2.2f));
        }

        // ═══════════════════════════════════════════════════════════════
        //  ESP overlay — mirrors the real toggles, demo numbers only
        // ═══════════════════════════════════════════════════════════════
        static void DemoLabel(ImDrawList* dl, float cx, float y, ImU32 col,
            const char* txt, ImFont* f, float fs) {
            ImVec2 sz = (f ? f->CalcTextSizeA(fs, FLT_MAX, 0.f, txt) : ImVec2(0, 0));
            dl->AddText(f, fs, ImVec2(cx - sz.x * 0.5f, y), col, txt);
        }

        static void DrawESPOverlay(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax,
            float bodyH) {
            using namespace Menu::ESP;

            ImVec2 cc((bmin.x + bmax.x) * 0.5f, (bmin.y + bmax.y) * 0.5f);
            float bw = bmax.x - bmin.x;

            // ── Box
            if (Box) {
                ImU32 bc = Col::F4(BoxColor, BoxAlpha);
                if (BoxGlow) {
                    for (int i = 7; i >= 1; --i) {
                        float k = (float)i / 7.f;
                        dl->AddRect(ImVec2(bmin.x - i, bmin.y - i),
                            ImVec2(bmax.x + i, bmax.y + i),
                            Col::A(bc, (int)((1.f - k) * BoxGlowIntensity * 90)),
                            BoxRounding, 0, BoxGlowThickness);
                    }
                }
                if (BoxFill) {
                    // Rounded solid fill: a multi-colour quad cannot round its
                    // own corners and would square off the ESP box.
                    ImU32 fillTop = Col::A(bc, (int)(BoxFillAlpha * 255));
                    ImU32 fillBot = Col::A(bc, (int)(BoxFillAlpha * 70));
                    dl->AddRectFilled(bmin, bmax,
                        Anim::MixCol(fillTop, fillBot, 0.5f), BoxRounding);
                }
                dl->AddRect(bmin, bmax, bc, BoxRounding, 0, BoxThickness);

                // corner ticks for a tactical look
                float tick = bw * 0.18f;
                ImU32 tc = Col::A(bc, 190);
                dl->AddLine(ImVec2(bmin.x, bmin.y), ImVec2(bmin.x + tick, bmin.y), tc, 2.f);
                dl->AddLine(ImVec2(bmin.x, bmin.y), ImVec2(bmin.x, bmin.y + tick), tc, 2.f);
                dl->AddLine(ImVec2(bmax.x, bmax.y), ImVec2(bmax.x - tick, bmax.y), tc, 2.f);
                dl->AddLine(ImVec2(bmax.x, bmax.y), ImVec2(bmax.x, bmax.y - tick), tc, 2.f);

                // enemy tag
                const char* tag = Lang::T("preview.enemy");
                ImVec2 tsz = CalcText(F_Semi(), 10.f, tag);
                ImVec2 tp(bmin.x, bmin.y - 18.f);
                dl->AddRectFilled(tp, ImVec2(tp.x + tsz.x + 10.f, tp.y + 13.f),
                    Col::A(bc, 40), 3.f);
                Text(F_Semi(), 10.f, ImVec2(tp.x + 5.f, tp.y + 2.f),
                    Col::A(bc, 235), tag);
            }

            // ── Health
            if (Health) {
                float barW = 4.f;
                ImVec2 h0(bmin.x - 9.f - barW, bmin.y);
                ImVec2 h1(bmin.x - 9.f, bmax.y);
                dl->AddRectFilled(ImVec2(h0.x - 1, h0.y - 1), ImVec2(h1.x + 1, h1.y + 1),
                    IM_COL32(0, 0, 0, 170), 3.f);
                dl->AddRectFilled(h0, h1, IM_COL32(30, 32, 39, 255), 2.f);
                float k = 0.78f;
                ImVec2 f0(h0.x, h1.y - (h1.y - h0.y) * k);
                ImU32 low = Col::F4(HealthColorLow, HealthAlpha);
                ImU32 full = Col::F4(HealthColorFull, HealthAlpha);
                dl->AddRectFilled(f0, h1,
                    Anim::MixCol(low, full, 0.55f), 2.f);
                dl->AddRectFilled(ImVec2(f0.x, f0.y), ImVec2(f0.x + barW, f0.y + 1.f),
                    IM_COL32(255, 255, 255, 70));
                if (HealthText)
                    DemoLabel(dl, f0.x - 8.f, f0.y - 4.f, Col::F4(HealthTextColor),
                        "78", F_Small(), FS_Small());
            }

            // ── Armor
            if (Armor) {
                float barW = 4.f;
                ImVec2 a0(bmax.x + 9.f, bmin.y);
                ImVec2 a1(bmax.x + 9.f + barW, bmax.y);
                dl->AddRectFilled(ImVec2(a0.x - 1, a0.y - 1), ImVec2(a1.x + 1, a1.y + 1),
                    IM_COL32(0, 0, 0, 170), 3.f);
                dl->AddRectFilled(a0, a1, IM_COL32(30, 32, 39, 255), 2.f);
                float k = 0.61f;
                ImU32 ac = Col::F4(ArmorColor, ArmorAlpha);
                dl->AddRectFilled(ImVec2(a0.x, a1.y - (a1.y - a0.y) * k), a1, ac, 2.f);
            }

            // ── Name
            if (Name) {
                const char* nm = Lang::T("preview.player");
                if (NameBg) {
                    ImVec2 tsz = CalcText(F_Semi(), FS_Small(), nm);
                    ImVec2 n0(cc.x - tsz.x * 0.5f - 5.f, bmin.y - 36.f);
                    dl->AddRectFilled(n0, ImVec2(n0.x + tsz.x + 10.f, n0.y + 15.f),
                        Col::F4(NameBgColor, 1.f), 3.f);
                }
                DemoLabel(dl, cc.x, bmin.y - 34.f, Col::F4(NameColor, NameAlpha),
                    nm, F_Semi(), FS_Small());
            }

            // ── Weapon
            if (Weapon) {
                DemoLabel(dl, cc.x, bmax.y + 5.f, Col::F4(WeaponColor, WeaponAlpha),
                    "AK-47", F_Medium(), FS_Small());
            }

            // ── Distance
            if (Distance) {
                DemoLabel(dl, cc.x, bmax.y + 19.f, Col::F4(DistanceColor, DistanceAlpha),
                    "24 m", F_Body(), FS_Small());
            }

            // ── Head dot
            if (HeadDot) {
                ImU32 hdc = Col::F4(HeadDotColor, HeadDotAlpha);
                dl->AddCircleFilled(ImVec2(cc.x, bmin.y + bodyH * 0.10f),
                    HeadDotSize, hdc, 20);
                dl->AddCircleFilled(ImVec2(cc.x, bmin.y + bodyH * 0.10f),
                    HeadDotSize + 2.f, Col::A(hdc, 40), 20);
            }

            // ── Skeleton
            if (Skeleton) {
                float s = bodyH / 200.f;
                auto S = [&](float v) { return v * s; };
                ImU32 sc = Col::F4(SkeletonColor, SkeletonAlpha);
                auto L = [&](float x1, float y1, float x2, float y2) {
                    dl->AddLine(ImVec2(cc.x + x1, bmin.y + y1 * s),
                        ImVec2(cc.x + x2, bmin.y + y2 * s), sc, SkeletonThickness);
                };
                L(0, 34, 0, 46);
                L(0, 46, 0, 70);
                L(0, 70, 0, 92);
                L(0, 50, -22, 58);
                L(0, 50, 22, 58);
                L(-22, 58, -31, 78);
                L(22, 58, 31, 78);
                L(0, 92, -10, 104);
                L(0, 92, 10, 104);
                L(-10, 104, -12, 148);
                L(10, 104, 12, 148);
            }
        }

        // ═══════════════════════════════════════════════════════════════
        //  Public Render
        // ═══════════════════════════════════════════════════════════════
        inline void Render(float width, float height) {
            ImGui::BeginChild("##preview", ImVec2(width, height),
                ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 wp = ImGui::GetWindowPos();
            ImVec2 ws = ImGui::GetWindowSize();
            ImVec2 wMax(wp.x + ws.x, wp.y + ws.y);
            float t = Anim::g_kit.time;
            ImU32 accent = Col::Accent();

            // ─── card surface
            const float PR = Anim::Clamp(Style::g_radiusCard, 0.f, 24.f);
            SoftShadow(dl, wp, wMax, PR, 0.6f, 5);
            dl->AddRectFilled(wp, wMax, Col::F4(SURFACE_CARD), PR);
            dl->AddRectFilledMultiColor(
                ImVec2(wp.x + PR, wp.y),
                ImVec2(wMax.x - PR, wp.y + ws.y * 0.5f),
                Col::A(accent, 12), Col::A(accent, 5),
                IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0));
            dl->AddRect(wp, wMax, Col::F4(BORDER_DEFAULT), PR, 0, 1.f);
            dl->AddLine(ImVec2(wp.x + PR, wp.y + 1.f),
                ImVec2(wMax.x - PR, wp.y + 1.f),
                Col::A(IM_COL32(255, 255, 255, 255), 14), 1.f);

            // ─── header
            ImVec2 tile(wp.x + 11.f, wp.y + 11.f);
            dl->AddRectFilled(tile, ImVec2(tile.x + 18.f, tile.y + 18.f),
                Col::A(accent, 30), 5.f);
            Icons::IconDrawCenter("eye", tile.x + 9.f, tile.y + 9.f, 12.f,
                Col::A(accent, 240));

            Text(F_Semi(), FS_Small(), ImVec2(wp.x + 35.f, wp.y + 13.f),
                Col::F4(TEXT_SECONDARY), Lang::T("preview.title"));

            float dotA = 0.55f + 0.45f * sinf(t * 2.4f);
            dl->AddCircleFilled(ImVec2(wMax.x - 43.f, wp.y + 20.f), 2.4f,
                Col::A(accent, (int)(dotA * 230.f)), 10);
            Text(F_Medium(), FS_Small(), ImVec2(wMax.x - 37.f, wp.y + 14.f),
                Col::A(accent, 220), Lang::T("preview.demo"));

            dl->AddLine(ImVec2(wp.x + 11.f, wp.y + 37.f),
                ImVec2(wMax.x - 11.f, wp.y + 37.f),
                Col::A(IM_COL32(255, 255, 255, 255), 12), 1.f);

            // ─── viewport
            const float FOOT = 24.f;
            ImVec2 c0(wp.x + 10.f, wp.y + 45.f);
            ImVec2 c1(wp.x + ws.x - 10.f, wp.y + ws.y - FOOT - 8.f);
            float areaW = c1.x - c0.x;
            float areaH = c1.y - c0.y;
            if (areaW < 24.f || areaH < 24.f) {
                ImGui::EndChild();
                return;
            }

            dl->AddRectFilled(c0, c1, Col::F4(SURFACE_DEEP), RADIUS_SMALL);
            dl->AddRect(c0, c1, Col::A(IM_COL32(255, 255, 255, 255), 9),
                RADIUS_SMALL, 0, 1.f);

            dl->PushClipRect(c0, c1, true);

            // grid
            for (float x = c0.x + 18.f; x < c1.x; x += 18.f)
                dl->AddLine(ImVec2(x, c0.y), ImVec2(x, c1.y),
                    IM_COL32(255, 255, 255, 6), 1.f);
            for (float y = c0.y + 18.f; y < c1.y; y += 18.f)
                dl->AddLine(ImVec2(c0.x, y), ImVec2(c1.x, y),
                    IM_COL32(255, 255, 255, 6), 1.f);
            for (float x = c0.x; x < c1.x; x += 72.f)
                dl->AddLine(ImVec2(x, c0.y), ImVec2(x, c1.y),
                    IM_COL32(255, 255, 255, 3), 1.f);
            for (float y = c0.y; y < c1.y; y += 72.f)
                dl->AddLine(ImVec2(c0.x, y), ImVec2(c1.x, y),
                    IM_COL32(255, 255, 255, 3), 1.f);

            // radial accent glow behind the model
            {
                ImVec2 gc(c0.x + areaW * 0.5f, c0.y + areaH * 0.64f);
                float pulse = 0.72f + 0.28f * sinf(t * 0.9f);
                for (int i = 0; i < 9; ++i) {
                    float k = (float)i / 9.f;
                    dl->AddCircleFilled(gc, 18.f + k * areaH * 0.45f,
                        Col::A(accent, (int)((1.f - k) * 3.2f * pulse)), 40);
                }
                // floor shadow (rect approximation keeps API compatibility)
                float floorY = c0.y + areaH * 0.9f;
                dl->AddRectFilled(
                    ImVec2(gc.x - areaW * 0.28f, floorY - 3.f),
                    ImVec2(gc.x + areaW * 0.28f, floorY + 3.f),
                    Col::A(accent, 24), 999.f);
            }

            // corner brackets
            {
                float b = 10.f;
                ImU32 bc = Col::A(accent, 90);
                ImVec2 p00(c0.x + 5.f, c0.y + 5.f);
                ImVec2 p11(c1.x - 5.f, c1.y - 5.f);
                dl->AddLine(p00, ImVec2(p00.x + b, p00.y), bc, 1.5f);
                dl->AddLine(p00, ImVec2(p00.x, p00.y + b), bc, 1.5f);
                dl->AddLine(p11, ImVec2(p11.x - b, p11.y), bc, 1.5f);
                dl->AddLine(p11, ImVec2(p11.x, p11.y - b), bc, 1.5f);
            }

            // scanline
            {
                float sl = fmodf(t * 0.28f, 1.f);
                float sy = c0.y + 4.f + sl * (areaH - 8.f);
                dl->AddRectFilledMultiColor(
                    ImVec2(c0.x, sy - 1.f), ImVec2(c1.x, sy + 1.f),
                    IM_COL32(255, 255, 255, 0), Col::A(accent, 22),
                    Col::A(accent, 22), IM_COL32(255, 255, 255, 0));
                dl->AddLine(ImVec2(c0.x, sy), ImVec2(c1.x, sy),
                    Col::A(accent, 55), 1.f);
            }

            dl->PopClipRect();

            // ─── model
            ImVec2 savedCursor = ImGui::GetCursorScreenPos();
            ImGui::SetCursorScreenPos(c0);
            ImGui::Dummy(ImVec2(areaW, areaH));

            bool modelDrawn = false;
            if (MeshPreview::IsLoaded() || StlPreview::IsLoaded()) {
                ImGui::SetCursorScreenPos(c0);
                if (MeshPreview::IsLoaded()) {
                    MeshPreview::Render(ImVec2(areaW, areaH));
                    modelDrawn = true;
                }
                else if (StlPreview::IsLoaded()) {
                    StlPreview::Render(ImVec2(areaW, areaH));
                    modelDrawn = true;
                }
            }

            ImVec2 cc((c0.x + c1.x) * 0.5f, (c0.y + c1.y) * 0.5f);
            float bodyH = areaH * 0.76f;
            float bodyW = bodyH * 0.42f;
            ImVec2 bmin(cc.x - bodyW * 0.5f, cc.y - bodyH * 0.5f);
            ImVec2 bmax(cc.x + bodyW * 0.5f, cc.y + bodyH * 0.5f);

            if (!modelDrawn) DrawFallbackMannequin(dl, bmin, bmax);
            DrawESPOverlay(dl, bmin, bmax, bodyH);

            ImGui::SetCursorScreenPos(savedCursor);
            // Commit the cursor restore as an item: ImGui 1.92 asserts if a
            // window ends right after SetCursorScreenPos() without an item.
            ImGui::Dummy(ImVec2(0.f, 0.f));

            // ─── footer legend
            float fy = wp.y + ws.y - FOOT + 2.f;
            float fx = wp.x + 10.f;
            struct Legend { bool on; const char* txt; ImU32 col; };
            Legend legend[] = {
                { ESP::Box,      "BOX",    Col::A(accent, 220) },
                { ESP::Health,   "HP",     Col::F4(COLOR_SUCCESS) },
                { ESP::Armor,    "AP",     Col::F4(COLOR_INFO) },
                { ESP::Name,     "NAME",   Col::F4(TEXT_SECONDARY) },
                { ESP::Skeleton, "BONES",  Col::F4(TEXT_SECONDARY) },
            };
            int drawn = 0;
            for (auto& l : legend) {
                if (!l.on) continue;
                float tw = CalcText(F_Medium(), 10.f, l.txt).x;
                if (fx + tw + 16.f > wMax.x - 9.f) break;
                dl->AddRectFilled(ImVec2(fx, fy + 2.f), ImVec2(fx + 5.f, fy + 7.f),
                    l.col, 1.5f);
                Text(F_Medium(), 10.f, ImVec2(fx + 8.f, fy + 1.f),
                    Col::F4(TEXT_MUTED), l.txt);
                fx += tw + 18.f;
                ++drawn;
            }
            if (drawn == 0) {
                Text(F_Body(), 10.f, ImVec2(wp.x + 10.f, fy + 1.f),
                    Col::F4(TEXT_MUTED), Lang::T("preview.no_elements"));
            }

            TextRight(F_Body(), 10.f, wMax.x - 10.f, fy + 1.f,
                Col::F4(TEXT_DISABLED), Lang::T("preview.local"));

            ImGui::EndChild();
        }
    }
} // namespace Menu
