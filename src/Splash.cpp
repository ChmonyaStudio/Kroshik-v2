// Splash.cpp — Kroshik v7 · logo flight intro
// Timeline:
//   0.00  rounded-square mark flies in from behind the bottom-left corner,
//         rotating and scaling up
//   0.24  one pulse + mini flash glow behind the mark
//   0.40  vertical "helicopter" spin (Y-axis) with a small lift
//   0.62  the mark flies into the menu titlebar logo slot while a ghost of
//         the shell fades in behind it
//   0.86  the mark settles into the slot and the splash fades away
//
// The mark is drawn procedurally so it works even without assets; if
// assets/icons/logo.png exists it is used for the resting pose.
#include "Splash.h"
#include "Menu.h"
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuLang.h"
#include "MenuIcons.h"
#include "IconCache.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <Windows.h>
#include <cmath>
#include <cstdio>

namespace Splash {

    using namespace Menu::Style;
    using namespace Menu;

    // ═══════════════════════════════════════════════════════════════
    //  STATE
    // ═══════════════════════════════════════════════════════════════
    static bool  g_active = false;
    static float g_t = 0.f;
    static float g_dur = 2.4f;

    static constexpr float PI = 3.14159265358979f;

    static float Clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
    static float Smooth(float t) {
        t = Clamp01(t);
        return t * t * (3.f - 2.f * t);
    }
    static ImU32 A(ImU32 c, float a) {
        int aa = (int)(((c >> 24) & 0xFF) * Clamp01(a));
        if (aa < 0) aa = 0; if (aa > 255) aa = 255;
        return (c & 0x00FFFFFF) | ((aa & 0xFF) << 24);
    }
    static ImU32 Mix(ImU32 a, ImU32 b, float t) {
        ImVec4 ca = ImGui::ColorConvertU32ToFloat4(a);
        ImVec4 cb = ImGui::ColorConvertU32ToFloat4(b);
        return ImGui::ColorConvertFloat4ToU32(ImVec4(
            ca.x + (cb.x - ca.x) * t, ca.y + (cb.y - ca.y) * t,
            ca.z + (cb.z - ca.z) * t, ca.w + (cb.w - ca.w) * t));
    }

    // ═══════════════════════════════════════════════════════════════
    //  ROUNDED, ROTATED QUAD
    // ═══════════════════════════════════════════════════════════════
    static int RoundedPoints(ImVec2 c, float hw, float hh, float r, float ang,
        ImVec2* out) {
        float rr = r;
        if (rr > hw) rr = hw;
        if (rr > hh) rr = hh;
        if (rr < 0.f) rr = 0.f;
        float ca = cosf(ang), sa = sinf(ang);
        auto R = [&](float x, float y) {
            return ImVec2(c.x + x * ca - y * sa, c.y + x * sa + y * ca);
        };
        int n = 0;
        auto arc = [&](float cx, float cy, float a0) {
            for (int i = 0; i <= 4; ++i) {
                float a = a0 + (PI * 0.5f) * ((float)i / 4.f);
                out[n++] = R(cx + cosf(a) * rr, cy + sinf(a) * rr);
            }
        };
        arc(hw - rr, -(hh - rr), -PI * 0.5f);
        arc(hw - rr, hh - rr, 0.f);
        arc(-(hw - rr), hh - rr, PI * 0.5f);
        arc(-(hw - rr), -(hh - rr), PI);
        return n;
    }

    static void RoundedQuadFilled(ImDrawList* dl, ImVec2 c, float hw, float hh,
        float r, float ang, ImU32 col) {
        ImVec2 pts[24];
        int n = RoundedPoints(c, hw, hh, r, ang, pts);
        dl->AddConvexPolyFilled(pts, n, col);
    }

    static void RoundedQuadOutline(ImDrawList* dl, ImVec2 c, float hw, float hh,
        float r, float ang, ImU32 col, float thick) {
        ImVec2 pts[24];
        int n = RoundedPoints(c, hw, hh, r, ang, pts);
        dl->AddPolyline(pts, n, col, ImDrawFlags_Closed, thick);
    }

    // ═══════════════════════════════════════════════════════════════
    //  LOGO
    // ═══════════════════════════════════════════════════════════════
    static void DrawLogo(ImDrawList* dl, ImVec2 c, float size, float rot,
        float scaleX, float alpha, float glow) {
        if (size < 2.f || alpha <= 0.001f) return;

        ImU32 accent = ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_CheckMark]);
        ImU32 accent2 = ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_SliderGrabActive]);
        if (accent2 == 0) accent2 = accent;

        float hw = size * 0.5f;
        float hh = size * 0.5f;
        float r = size * 0.26f;
        float sx = scaleX;
        if (sx < 0.f) sx = 0.f;

        // outer glow
        if (glow > 0.01f) {
            for (int i = 5; i >= 1; --i) {
                float k = (float)i / 5.f;
                RoundedQuadFilled(dl, c, hw * (1.f + k * 0.42f),
                    hh * (1.f + k * 0.42f), r * (1.f + k * 0.4f), rot,
                    A(accent, alpha * (1.f - k) * 0.16f * glow));
            }
        }

        // body — rotated rounded square, X scaled for the Y-axis spin
        ImVec2 body[24];
        int bn = RoundedPoints(c, hw * sx, hh, r * sx, rot, body);
        dl->AddConvexPolyFilled(body, bn, A(Mix(accent, accent2, 0.35f), alpha));

        // inner top highlight
        if (sx > 0.35f) {
            RoundedQuadFilled(dl, ImVec2(c.x, c.y - hh * 0.28f),
                hw * sx * 0.82f, hh * 0.36f, r * sx * 0.8f, rot,
                A(IM_COL32(255, 255, 255, 255), alpha * 0.14f));
        }

        // Draw logo.ico instead of procedural crosshair
        ImTextureID logoTex = ::IconCache::Get("logo", (int)size);
        if (logoTex) {
            float ca = cosf(rot), sa = sinf(rot);
            auto P = [&](float x, float y) {
                x *= sx;
                return ImVec2(c.x + x * ca - y * sa, c.y + x * sa + y * ca);
            };
            ImVec2 tl = P(-hw, -hh);
            ImVec2 tr = P(hw, -hh);
            ImVec2 br = P(hw, hh);
            ImVec2 bl = P(-hw, hh);
            dl->AddImageQuad(logoTex, tl, tr, br, bl,
                ImVec2(0, 0), ImVec2(1, 0), ImVec2(1, 1), ImVec2(0, 1),
                A(IM_COL32_WHITE, alpha));
        }

        // border
        RoundedQuadOutline(dl, c, hw * sx, hh, r * sx, rot,
            A(IM_COL32(255, 255, 255, 255), alpha * 0.30f), 1.f);
        RoundedQuadOutline(dl, c, hw * sx * 0.94f, hh * 0.94f, r * sx * 0.94f, rot,
            A(accent, alpha * 0.55f), 1.f);
    }

    // ═══════════════════════════════════════════════════════════════
    //  PUBLIC API
    // ═══════════════════════════════════════════════════════════════
    void Start() {
        g_active = true;
        g_t = 0.f;
        g_dur = Menu::UI::splashDuration;
        if (g_dur < 1.2f) g_dur = 1.2f;
        if (g_dur > 4.5f) g_dur = 4.5f;

        // Play splash sound
        const char* splashSound = "C:\\kroshikv2\\assets\\sounds\\startup.wav";
        if (GetFileAttributesA(splashSound) != INVALID_FILE_ATTRIBUTES) {
            PlaySoundA(splashSound, nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
        }
    }

    bool IsActive() { return g_active; }

    void Skip() { g_active = false; }

    void Shutdown() { g_active = false; }

    bool Render(float w, float h) {
        if (!g_active) return false;
        if (w <= 1.f || h <= 1.f) return false;

        float dt = ImGui::GetIO().DeltaTime;
        if (dt <= 0.f || dt > 0.1f) dt = 1.f / 144.f;
        g_t += dt;

        if (g_t >= g_dur) {
            g_active = false;
            return false;
        }

        // skip: click / space / esc after a short grace period
        if (g_t > 0.25f &&
            (ImGui::IsKeyPressed(ImGuiKey_Space, false) ||
             ImGui::IsKeyPressed(ImGuiKey_Escape, false) ||
             ImGui::IsMouseClicked(ImGuiMouseButton_Left))) {
            g_active = false;
            return false;
        }

        ImDrawList* dl = ImGui::GetForegroundDrawList();
        float u = Clamp01(g_t / g_dur);

        ImU32 accent = ImGui::GetColorU32(ImGui::GetStyle().Colors[ImGuiCol_CheckMark]);
        float glowStrength = Menu::UI::splashGlow;
        float spinSpeed = Menu::UI::splashSpinSpeed;
        float logoScale = Menu::UI::splashLogoScale;
        float fadeK = Menu::UI::splashFade;

        // ── default geometry / landing slot
        float winW = WINDOW_W_DEFAULT, winH = WINDOW_H_DEFAULT;
        if (winW > w - 12.f) winW = w - 12.f;
        if (winH > h - 12.f) winH = h - 12.f;
        if (winW < WINDOW_W_MIN) winW = WINDOW_W_MIN;
        if (winH < WINDOW_H_MIN) winH = WINDOW_H_MIN;
        ImVec2 wp((w - winW) * 0.5f, (h - winH) * 0.5f);
        ImVec2 slot(wp.x + 12.f + 14.f, wp.y + TITLEBAR_HEIGHT * 0.5f);
        if (Menu::g_logoValid) {
            slot = ImVec2(Menu::g_logoScreenPos.x + Menu::g_logoSize * 0.5f,
                Menu::g_logoScreenPos.y + Menu::g_logoSize * 0.5f);
        }

        // ── background fade (splash → live menu)
        float bgA = 1.f - Smooth((u - 0.58f) / 0.42f);
        dl->AddRectFilled(ImVec2(0, 0), ImVec2(w, h),
            IM_COL32(7, 8, 11, (int)(bgA * 255.f)));

        // faint radial spotlight
        if (bgA > 0.01f) {
            ImVec2 c(w * 0.5f, h * 0.44f);
            for (int i = 10; i >= 1; --i) {
                float k = (float)i / 10.f;
                dl->AddCircleFilled(c, 30.f + k * w * 0.26f,
                    A(accent, bgA * (1.f - k) * 0.020f * (0.6f + glowStrength)), 40);
            }
            // subtle grid
            ImU32 g = IM_COL32(255, 255, 255, (int)(bgA * 6.f));
            for (float x = 0.f; x < w; x += 48.f)
                dl->AddLine(ImVec2(x, 0), ImVec2(x, h), g, 1.f);
            for (float y = 0.f; y < h; y += 48.f)
                dl->AddLine(ImVec2(0, y), ImVec2(w, y), g, 1.f);
        }

        // ── timeline
        const float T_IN = 0.24f;
        const float T_PULSE = 0.40f;
        const float T_SPIN = 0.62f;
        const float T_LAND = 0.86f;

        float S = 96.f * (logoScale > 0.1f ? logoScale : 1.f);
        if (S < 54.f) S = 54.f;
        if (S > 190.f) S = 190.f;

        ImVec2 center(w * 0.5f, h * 0.44f);
        ImVec2 start(-S * 0.95f, h + S * 0.95f);

        ImVec2 pos = center;
        float size = S;
        float rot = 0.f;
        float sx = 1.f;
        float alpha = 1.f;
        float glow = 0.f;
        float flash = 0.f;
        float labelAlpha = 0.f;

        if (u < T_IN) {
            float k = Menu::Anim::Ease::OutCubic(u / T_IN);
            pos = Menu::Anim::Bezier3(start,
                ImVec2(w * 0.10f, h * 0.94f),
                ImVec2(w * 0.32f, h * 0.58f), center, k);
            rot = Menu::Anim::Lerp(-2.55f, 0.f, k);
            size = Menu::Anim::Lerp(S * 0.52f, S, k);
            glow = 0.35f + 0.45f * k;
            labelAlpha = k * 0.55f;
        }
        else if (u < T_PULSE) {
            float k = (u - T_IN) / (T_PULSE - T_IN);
            float pulse = sinf(k * PI);
            pos = center;
            size = S * (1.f + 0.11f * pulse);
            glow = 0.8f + 0.7f * pulse;
            flash = pulse;
            labelAlpha = 1.f - k * 0.35f;
        }
        else if (u < T_SPIN) {
            float k = (u - T_PULSE) / (T_SPIN - T_PULSE);
            float ang = k * PI * 3.0f * (spinSpeed > 0.1f ? spinSpeed : 1.f);
            pos = ImVec2(center.x, center.y - 28.f * Menu::Anim::Ease::InOutCubic(k));
            size = S * (1.f - 0.06f * k);
            sx = cosf(ang);
            rot = ang * 0.06f;
            glow = 0.55f + 0.25f * sinf(k * PI);
            labelAlpha = 1.f - k;
        }
        else if (u < T_LAND) {
            float k = Menu::Anim::Ease::InOutCubic((u - T_SPIN) / (T_LAND - T_SPIN));
            ImVec2 from(center.x, center.y - 28.f);
            pos = Menu::Anim::Bezier3(from,
                ImVec2(w * 0.30f, h * 0.24f),
                ImVec2(slot.x - 46.f, slot.y - 12.f), slot, k);
            size = Menu::Anim::Lerp(S * 0.94f, 28.f, k);
            float lastCos = cosf(PI * 3.0f * (spinSpeed > 0.1f ? spinSpeed : 1.f));
            sx = Menu::Anim::Lerp(lastCos, 1.f, k);
            rot = 0.f;
            glow = 0.6f * (1.f - k) + 0.2f;
            labelAlpha = 0.f;
        }
        else {
            float k = (u - T_LAND) / (1.f - T_LAND);
            pos = slot;
            size = 28.f;
            sx = 1.f;
            rot = 0.f;
            glow = 0.15f;
            alpha = 1.f - Smooth(k / fadeK);
            labelAlpha = 0.f;
        }

        // ── mini flash behind the mark
        if (flash > 0.01f) {
            float fr = size * (0.9f + 0.6f * flash);
            dl->AddCircleFilled(pos, fr, A(IM_COL32(255, 255, 255, 255),
                flash * 0.16f * glowStrength), 48);
            dl->AddCircleFilled(pos, fr * 0.55f, A(accent,
                flash * 0.30f * glowStrength), 40);
        }

        // ── brand wordmark under the mark
        if (labelAlpha > 0.01f && Icons::Title()) {
            const char* brand = Menu::Lang::T("splash.brand");
            ImVec2 ts = Icons::Title()->CalcTextSizeA(20.f, FLT_MAX, 0.f, brand);
            dl->AddText(Icons::Title(), 20.f,
                ImVec2(center.x - ts.x * 0.5f, center.y + S * 0.62f + 18.f),
                A(IM_COL32(245, 246, 250, 255), labelAlpha), brand);
            const char* sub = Menu::Lang::T("splash.sub");
            ImVec2 ss = Icons::Small()
                ? Icons::Small()->CalcTextSizeA(10.f, FLT_MAX, 0.f, sub)
                : ImVec2(0, 0);
            if (Icons::Small())
                dl->AddText(Icons::Small(), 10.f,
                    ImVec2(center.x - ss.x * 0.5f,
                        center.y + S * 0.62f + 42.f),
                    A(accent, labelAlpha * 0.75f), sub);
        }

        // ── the mark itself
        DrawLogo(dl, pos, size, rot, sx, alpha, glow);

        // ── skip hint
        if (Menu::UI::splashSkipHint && u < T_SPIN && Icons::Small()) {
            float a = 0.55f * (1.f - u / T_SPIN);
            const char* hint = Menu::Lang::T("splash.skip");
            ImVec2 hs = Icons::Small()->CalcTextSizeA(10.f, FLT_MAX, 0.f, hint);
            dl->AddText(Icons::Small(), 10.f,
                ImVec2(w * 0.5f - hs.x * 0.5f, h - 34.f),
                A(IM_COL32(255, 255, 255, 255), a), hint);
        }

        return true;
    }

} // namespace Splash
