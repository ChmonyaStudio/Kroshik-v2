// MenuAnim.h — Kroshik v7 · motion engine
// Frame-rate independent damping, springs, easing curves and the shared
// alpha multiplier used by every hand-drawn element.
#pragma once
#include "imgui/imgui.h"
#include <cmath>
#include <cstdint>

namespace Menu {
namespace Anim {

    // ═══════════════════════════════════════════════════════════════
    //  ANIM PRESET — 3 presets + Off
    // ═══════════════════════════════════════════════════════════════
    enum Preset : int {
        PRESET_OFF = 0,
        PRESET_SLOW,
        PRESET_NORMAL,
        PRESET_FAST,
        PRESET_COUNT
    };

    extern int   g_preset;
    extern bool  g_enabled;
    extern float g_speedScale;   // user multiplier (0.25 .. 3.0)

    // Global fade multiplier for the custom draw-list artwork.
    extern float g_alpha;

    inline float PresetMultiplier(int preset) {
        switch (preset) {
        case PRESET_OFF:    return 0.f;
        case PRESET_SLOW:   return 7.f;
        case PRESET_NORMAL: return 15.f;
        case PRESET_FAST:   return 30.f;
        default:            return 15.f;
        }
    }
    inline float Speed() {
        if (!g_enabled) return 0.f;
        float s = PresetMultiplier(g_preset);
        if (g_speedScale > 0.f) s *= g_speedScale;
        return s;
    }
    inline float SpeedClamped() {
        float s = Speed();
        if (s <= 0.f) return 0.f;
        return s < 0.5f ? 0.5f : (s > 80.f ? 80.f : s);
    }

    // ═══════════════════════════════════════════════════════════════
    //  MATH
    // ═══════════════════════════════════════════════════════════════
    inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
    inline float Clamp(float v, float lo, float hi) {
        return v < lo ? lo : (v > hi ? hi : v);
    }
    inline float Clamp01(float v) { return Clamp(v, 0.f, 1.f); }
    inline float Damp(float current, float target, float speed, float dt) {
        if (dt <= 0.f || speed <= 0.f) return target;
        float t = 1.f - expf(-speed * dt);
        return current + (target - current) * t;
    }
    inline float DampMul(float current, float target, float speed, float dt, float mul) {
        return Damp(current, target, speed * (mul > 0.f ? mul : 1.f), dt);
    }
    inline float Pulse(float time, float speed = 1.5f, float mn = 0.f, float mx = 1.f) {
        float s = 0.5f + 0.5f * sinf(time * speed);
        return mn + s * (mx - mn);
    }
    inline float Shimmer(float time, float speed = 0.7f) {
        float t = fmodf(time * speed, 1.f);
        return t < 0.f ? t + 1.f : t;
    }
    inline float Hash01(unsigned int x) {
        x ^= x >> 16; x *= 0x7feb352du;
        x ^= x >> 15; x *= 0x846ca68bu;
        x ^= x >> 16;
        return (float)(x & 0x00FFFFFFu) / 16777215.f;
    }
    inline float HashSigned(unsigned int x) { return Hash01(x) * 2.f - 1.f; }

    inline ImVec2 Bezier2(ImVec2 a, ImVec2 b, ImVec2 c, float t) {
        float u = 1.f - t;
        return ImVec2(
            u * u * a.x + 2.f * u * t * b.x + t * t * c.x,
            u * u * a.y + 2.f * u * t * b.y + t * t * c.y);
    }
    inline ImVec2 Bezier3(ImVec2 a, ImVec2 b, ImVec2 c, ImVec2 d, float t) {
        float u = 1.f - t;
        float uu = u * u, tt = t * t;
        return ImVec2(
            uu * u * a.x + 3.f * uu * t * b.x + 3.f * u * tt * c.x + tt * t * d.x,
            uu * u * a.y + 3.f * uu * t * b.y + 3.f * u * tt * c.y + tt * t * d.y);
    }

    // Critically-damped-ish spring for UI micro motion.
    struct Spring {
        float value = 0.f;
        float velocity = 0.f;

        float Step(float target, float stiffness, float damping, float dt) {
            if (dt <= 0.f) return value;
            const int steps = dt > 1.f / 60.f ? 2 : 1;
            const float h = dt / (float)steps;
            for (int i = 0; i < steps; ++i) {
                float force = (target - value) * stiffness - velocity * damping;
                velocity += force * h;
                value += velocity * h;
            }
            return value;
        }
        void Reset(float v) { value = v; velocity = 0.f; }
    };

    // ═══════════════════════════════════════════════════════════════
    //  COLOR HELPERS
    // ═══════════════════════════════════════════════════════════════
    inline ImU32 MixCol(ImU32 a, ImU32 b, float t) {
        ImVec4 ca = ImGui::ColorConvertU32ToFloat4(a);
        ImVec4 cb = ImGui::ColorConvertU32ToFloat4(b);
        return ImGui::ColorConvertFloat4ToU32(ImVec4(
            ca.x + (cb.x - ca.x) * t,
            ca.y + (cb.y - ca.y) * t,
            ca.z + (cb.z - ca.z) * t,
            ca.w + (cb.w - ca.w) * t));
    }
    inline ImU32 WithAlpha(ImU32 col, int a) {
        return (col & 0x00FFFFFF) | ((a & 0xFF) << 24);
    }
    inline ImU32 WithAlphaF(ImU32 col, float a) {
        return (col & 0x00FFFFFF) | (((int)(a * 255.f) & 0xFF) << 24);
    }
    inline ImU32 MulAlpha(ImU32 col, float aMul) {
        int a = (int)(((col >> 24) & 0xFF) * aMul);
        if (a < 0) a = 0;
        if (a > 255) a = 255;
        return (col & 0x00FFFFFF) | ((a & 0xFF) << 24);
    }
    inline ImU32 Fade(ImU32 col) { return MulAlpha(col, g_alpha); }
    inline ImU32 Col(const ImVec4& c, float aMul = 1.f) {
        return ImGui::ColorConvertFloat4ToU32(
            ImVec4(c.x, c.y, c.z, c.w * aMul));
    }

    // ═══════════════════════════════════════════════════════════════
    //  EASING
    // ═══════════════════════════════════════════════════════════════
    namespace Ease {
        inline float Linear(float t)     { return t; }
        inline float InQuad(float t)     { return t * t; }
        inline float OutQuad(float t)    { float u = 1.f - t; return 1.f - u * u; }
        inline float InCubic(float t)    { return t * t * t; }
        inline float OutCubic(float t)   { float u = 1.f - t; return 1.f - u * u * u; }
        inline float OutQuart(float t)   { float u = 1.f - t; return 1.f - u * u * u * u; }
        inline float OutQuint(float t)   { float u = 1.f - t; return 1.f - u * u * u * u * u; }
        inline float OutExpo(float t) {
            return t >= 1.f ? 1.f : 1.f - powf(2.f, -10.f * t);
        }
        inline float OutCirc(float t) {
            float u = t - 1.f;
            return sqrtf(1.f - u * u);
        }
        inline float InOutSine(float t) {
            return -(cosf(3.14159265f * t) - 1.f) * 0.5f;
        }
        inline float InOutCubic(float t) {
            return t < 0.5f ? 4.f * t * t * t
                : 1.f - powf(-2.f * t + 2.f, 3.f) * 0.5f;
        }
        inline float InOutQuart(float t) {
            return t < 0.5f ? 8.f * t * t * t * t
                : 1.f - powf(-2.f * t + 2.f, 4.f) * 0.5f;
        }
        inline float SmoothStep(float t) {
            return t * t * (3.f - 2.f * t);
        }
        inline float OutBack(float t) {
            const float c1 = 1.70158f, c3 = c1 + 1.f;
            return 1.f + c3 * powf(t - 1.f, 3.f) + c1 * powf(t - 1.f, 2.f);
        }
        inline float OutBackSoft(float t) {
            const float c1 = 0.9f, c3 = c1 + 1.f;
            return 1.f + c3 * powf(t - 1.f, 3.f) + c1 * powf(t - 1.f, 2.f);
        }
        inline float OutBounce(float t) {
            const float n1 = 7.5625f, d1 = 2.75f;
            if (t < 1.f / d1) return n1 * t * t;
            if (t < 2.f / d1) { t -= 1.5f / d1; return n1 * t * t + 0.75f; }
            if (t < 2.5f / d1) { t -= 2.25f / d1; return n1 * t * t + 0.9375f; }
            t -= 2.625f / d1; return n1 * t * t + 0.984375f;
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  GLOBAL KIT
    // ═══════════════════════════════════════════════════════════════
    struct Kit {
        float dt = 1.f / 144.f;
        float time = 0.f;
        unsigned long long frame = 0;

        void Tick() {
            float d = ImGui::GetIO().DeltaTime;
            if (d <= 0.f || d > 0.10f) d = 1.f / 144.f;
            dt = d;
            time += dt;
            ++frame;
        }
    };
    extern Kit g_kit;

    // ═══════════════════════════════════════════════════════════════
    //  STATE-BASED HELPERS (ImGui state storage)
    // ═══════════════════════════════════════════════════════════════
    inline float HoverAnim(ImGuiID id, bool hovered) {
        ImGuiStorage* st = ImGui::GetStateStorage();
        ImGuiID hid = id ^ 0x48AE1;
        float v = st->GetFloat(hid, 0.f);
        v = Damp(v, hovered ? 1.f : 0.f, Speed(), g_kit.dt);
        if (v < 0.001f) v = 0.f;
        if (v > 0.999f) v = 1.f;
        st->SetFloat(hid, v);
        return v;
    }
    inline float StateAnim(ImGuiID id, bool state) {
        ImGuiID sid = id ^ 0xB661;
        ImGuiStorage* st = ImGui::GetStateStorage();
        float v = st->GetFloat(sid, state ? 1.f : 0.f);
        v = Damp(v, state ? 1.f : 0.f, Speed(), g_kit.dt);
        if (v < 0.001f) v = 0.f;
        if (v > 0.999f) v = 1.f;
        st->SetFloat(sid, v);
        return v;
    }
    inline float ExpandAnim(ImGuiID id, bool open) {
        ImGuiID eid = id ^ 0xE4A21;
        ImGuiStorage* st = ImGui::GetStateStorage();
        float v = st->GetFloat(eid, open ? 1.f : 0.f);
        v = Damp(v, open ? 1.f : 0.f, Speed(), g_kit.dt);
        if (v < 0.001f) v = 0.f;
        if (v > 0.999f) v = 1.f;
        st->SetFloat(eid, v);
        return v;
    }
    // Smooths an arbitrary continuous value (slider fill, meters, etc.)
    inline float ValueAnim(ImGuiID id, float target, float speedMul = 1.f) {
        ImGuiID vid = id ^ 0x5EED1;
        ImGuiStorage* st = ImGui::GetStateStorage();
        float v = st->GetFloat(vid, target);
        v = Damp(v, target, Speed() * (speedMul > 0.f ? speedMul : 1.f), g_kit.dt);
        st->SetFloat(vid, v);
        return v;
    }

} // namespace Anim
} // namespace Menu
