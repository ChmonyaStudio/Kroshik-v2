// Anim.h — Kroshik v3 · FIXED
#pragma once
#include "imgui/imgui.h"
#include <cmath>
#include <cstdint>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

namespace Anim {

    // ════════════════════════════════════════════════════════════
    //  MATH
    // ════════════════════════════════════════════════════════════
    inline float LerpF(float a, float b, float t) { return a + (b - a) * t; }
    inline float ClampF(float v, float lo, float hi) {
        return v < lo ? lo : (v > hi ? hi : v);
    }
    inline float SaturateF(float v) { return ClampF(v, 0.f, 1.f); }

    inline float Damp(float current, float target, float speed, float dt) {
        if (dt <= 0.f || speed <= 0.f) return current;
        float t = 1.f - expf(-speed * dt);
        return current + (target - current) * t;
    }

    inline float PingPong(float time, float speed = 1.f) {
        float t = fmodf(time * speed, 2.f);
        return t < 1.f ? t : 2.f - t;
    }
    inline float Pulse(float time, float speed = 1.5f,
        float minV = 0.f, float maxV = 1.f) {
        float s = 0.5f + 0.5f * sinf(time * speed);
        return minV + s * (maxV - minV);
    }
    inline float Shimmer(float time, float speed = 0.7f) {
        return fmodf(time * speed, 1.f);
    }

    // ════════════════════════════════════════════════════════════
    //  COLOR
    // ════════════════════════════════════════════════════════════
    inline ImU32 Col(const ImVec4& c, float aMul = 1.f) {
        return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, c.w * aMul));
    }
    inline ImVec4 LerpC(const ImVec4& a, const ImVec4& b, float t) {
        return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
            a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
    }
    inline ImU32 MixCol(ImU32 a, ImU32 b, float t) {
        return ImGui::ColorConvertFloat4ToU32(LerpC(
            ImGui::ColorConvertU32ToFloat4(a),
            ImGui::ColorConvertU32ToFloat4(b), t));
    }
    inline ImU32 WithAlpha(ImU32 col, float a) {
        ImVec4 c = ImGui::ColorConvertU32ToFloat4(col);
        return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, a));
    }

    // ════════════════════════════════════════════════════════════
    //  EASING
    // ════════════════════════════════════════════════════════════
    namespace Ease {
        inline float Linear(float t) { return t; }
        inline float InQuad(float t) { return t * t; }
        inline float OutQuad(float t) { float u = 1.f - t; return 1.f - u * u; }
        inline float InOutQuad(float t) {
            return t < 0.5f ? 2.f * t * t : 1.f - powf(-2.f * t + 2.f, 2.f) * 0.5f;
        }
        inline float InCubic(float t) { return t * t * t; }
        inline float OutCubic(float t) { float u = 1.f - t; return 1.f - u * u * u; }
        inline float InOutCubic(float t) {
            return t < 0.5f ? 4.f * t * t * t
                : 1.f - powf(-2.f * t + 2.f, 3.f) * 0.5f;
        }
        inline float OutQuart(float t) { float u = 1.f - t; return 1.f - u * u * u * u; }
        inline float OutQuint(float t) { float u = 1.f - t; return 1.f - u * u * u * u * u; }
        inline float InSine(float t) { return 1.f - cosf(t * PI * 0.5f); }
        inline float OutSine(float t) { return sinf(t * PI * 0.5f); }
        inline float InOutSine(float t) { return -(cosf(PI * t) - 1.f) * 0.5f; }
        inline float OutExpo(float t) {
            return t >= 1.f ? 1.f : 1.f - powf(2.f, -10.f * t);
        }
        inline float OutCirc(float t) {
            float u = t - 1.f; return sqrtf(1.f - u * u);
        }
        inline float OutBack(float t) {
            const float c1 = 1.70158f, c3 = c1 + 1.f;
            return 1.f + c3 * powf(t - 1.f, 3.f) + c1 * powf(t - 1.f, 2.f);
        }
        inline float OutElastic(float t) {
            if (t <= 0.f) return 0.f;
            if (t >= 1.f) return 1.f;
            const float c4 = (2.f * PI) / 3.f;
            return powf(2.f, -10.f * t) * sinf((t * 10.f - 0.75f) * c4) + 1.f;
        }
        inline float OutBounce(float t) {
            const float n1 = 7.5625f, d1 = 2.75f;
            if (t < 1.f / d1)        return n1 * t * t;
            else if (t < 2.f / d1) { t -= 1.5f / d1;   return n1 * t * t + 0.75f; }
            else if (t < 2.5f / d1) { t -= 2.25f / d1;  return n1 * t * t + 0.9375f; }
            else { t -= 2.625f / d1; return n1 * t * t + 0.984375f; }
        }
    }

    // ════════════════════════════════════════════════════════════
    //  GLOBAL KIT — FIX: dt никогда не 0
    // ════════════════════════════════════════════════════════════
    struct Kit {
        float dt = 1.f / 144.f;   // ★ fallback безопасный
        float time = 0.f;
        float timeUnscaled = 0.f;

        void Tick() {
            float d = ImGui::GetIO().DeltaTime;
            if (d <= 0.f || d > 0.10f) d = 1.f / 144.f;   // ★ fallback
            dt = d;
            time += dt;
            timeUnscaled += dt;
        }
        void Reset() { time = 0.f; timeUnscaled = 0.f; }
    };
    extern Kit g_kit;

    typedef float (*EaseFunc)(float);
    inline EaseFunc EaseFromIndex(int i) {
        switch (i) {
        case 0:  return &Ease::Linear;
        case 1:  return &Ease::InQuad;
        case 2:  return &Ease::OutQuad;
        case 3:  return &Ease::InOutQuad;
        case 4:  return &Ease::InCubic;
        case 5:  return &Ease::OutCubic;
        case 6:  return &Ease::InOutCubic;
        case 7:  return &Ease::OutQuart;
        case 8:  return &Ease::OutQuint;
        case 9:  return &Ease::InSine;
        case 10: return &Ease::OutSine;
        case 11: return &Ease::InOutSine;
        case 12: return &Ease::OutExpo;
        case 13: return &Ease::OutCirc;
        case 14: return &Ease::OutBack;
        case 15: return &Ease::OutElastic;
        case 16: return &Ease::OutBounce;
        default: return &Ease::OutCubic;
        }
    }

    inline const char* EaseName(int i) {
        static const char* names[] = {
            "Linear","InQuad","OutQuad","InOutQuad","InCubic","OutCubic",
            "InOutCubic","OutQuart","OutQuint","InSine","OutSine","InOutSine",
            "OutExpo","OutCirc","OutBack","OutElastic","OutBounce"
        };
        if (i < 0 || i > 16) i = 5;
        return names[i];
    }

    // ════════════════════════════════════════════════════════════
    //  STATE-BASED ANIMS — Frame-rate independent
    // ════════════════════════════════════════════════════════════
    inline float HoverAnim(ImGuiID id, bool hovered, float speed = 16.f) {
        if (speed <= 0.f) return hovered ? 1.f : 0.f;
        ImGuiStorage* st = ImGui::GetStateStorage();
        ImGuiID hid = id ^ 0x48AE1;
        float v = st->GetFloat(hid, 0.f);
        v = Damp(v, hovered ? 1.f : 0.f, speed, g_kit.dt);
        if (v < 0.001f) v = 0.f;
        if (v > 0.999f) v = 1.f;
        st->SetFloat(hid, v);
        return v;
    }

    inline float PressAnim(ImGuiID id, bool held, float speed = 22.f) {
        if (speed <= 0.f) return held ? 1.f : 0.f;
        ImGuiStorage* st = ImGui::GetStateStorage();
        ImGuiID pid = id ^ 0x9C7D3;
        float v = st->GetFloat(pid, 0.f);
        v = Damp(v, held ? 1.f : 0.f, speed, g_kit.dt);
        if (v < 0.001f) v = 0.f;
        if (v > 0.999f) v = 1.f;
        st->SetFloat(pid, v);
        return v;
    }

    inline float StateAnim(ImGuiID id, bool state, float speed = 16.f) {
        if (speed <= 0.f) return state ? 1.f : 0.f;
        ImGuiID sid = id ^ 0xB661;
        ImGuiStorage* st = ImGui::GetStateStorage();
        float v = st->GetFloat(sid, state ? 1.f : 0.f);
        v = Damp(v, state ? 1.f : 0.f, speed, g_kit.dt);
        if (v < 0.001f) v = 0.f;
        if (v > 0.999f) v = 1.f;
        st->SetFloat(sid, v);
        return v;
    }

    inline float ExpandAnim(ImGuiID id, bool open, float speed = 14.f) {
        if (speed <= 0.f) return open ? 1.f : 0.f;
        ImGuiID eid = id ^ 0xE4A21;
        ImGuiStorage* st = ImGui::GetStateStorage();
        float v = st->GetFloat(eid, open ? 1.f : 0.f);
        v = Damp(v, open ? 1.f : 0.f, speed, g_kit.dt);
        if (v < 0.001f) v = 0.f;
        if (v > 0.999f) v = 1.f;
        st->SetFloat(eid, v);
        return v;
    }

    // Legacy aliases
    inline float SelectedAnim(ImGuiID id, bool s, float speed = 14.f) {
        return StateAnim(id ^ 0xA551, s, speed);
    }
    inline float ActiveAnim(ImGuiID id, bool a, float speed = 16.f) {
        return StateAnim(id ^ 0xB661, a, speed);
    }

    // ════════════════════════════════════════════════════════════
    //  ANIMFLOAT / ANIMCOLOR
    // ════════════════════════════════════════════════════════════
    struct AnimFloat {
        float value = 0.f;
        float from = 0.f;
        float to = 0.f;
        float duration = 0.30f;
        float elapsed = 0.f;
        EaseFunc ease = &Ease::OutCubic;
        bool active = false;

        AnimFloat() = default;
        explicit AnimFloat(float v) : value(v), from(v), to(v) {}

        void To(float target, float dur = 0.30f, EaseFunc e = &Ease::OutCubic) {
            if (fabsf(value - target) < 1e-5f && !active) return;
            from = value; to = target;
            duration = (dur <= 0.f ? 0.001f : dur);
            ease = e; elapsed = 0.f; active = true;
        }
        void Snap(float v) { value = from = to = v; active = false; }
        void Update(float dt) {
            if (!active) return;
            elapsed += dt;
            float t = elapsed / duration;
            if (t >= 1.f) { value = to; active = false; return; }
            value = from + (to - from) * ease(t);
        }
        operator float() const { return value; }
    };

    struct AnimColor {
        AnimFloat r, g, b, a;
        AnimColor() {}
        AnimColor(const ImVec4& c) : r(c.x), g(c.y), b(c.z), a(c.w) {}
        void To(const ImVec4& t, float d = 0.25f, EaseFunc e = &Ease::OutCubic) {
            r.To(t.x, d, e); g.To(t.y, d, e);
            b.To(t.z, d, e); a.To(t.w, d, e);
        }
        void Snap(const ImVec4& c) {
            r.Snap(c.x); g.Snap(c.y); b.Snap(c.z); a.Snap(c.w);
        }
        void Update(float dt) {
            r.Update(dt); g.Update(dt); b.Update(dt); a.Update(dt);
        }
        ImVec4 Get() const { return ImVec4(r.value, g.value, b.value, a.value); }
    };

} // namespace Anim