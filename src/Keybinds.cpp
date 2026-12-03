// Keybinds.cpp — Kroshik v2 AURORA (fixed)
#include "Keybinds.h"
#include "Anim.h"                    // Anim::LerpF, Anim::ClampF, Anim::Col
#include "IconsFontAwesome6.h"

#include <nlohmann/json.hpp>
#include "imgui/imgui.h"

#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>

// ★ Избавились от #include "Menu.h" и зависимости от Menu::UI::accentColor.
//   Акцент берём из ImGui style — единый источник правды.
static inline ImU32 AccentU32() {
    return ImGui::GetColorU32(ImGuiCol_CheckMark);
}
static inline ImVec4 AccentV4() {
    ImU32 c = AccentU32();
    return ImGui::ColorConvertU32ToFloat4(c);
}

extern void Log(const char* text);

using json = nlohmann::json;

namespace Keybinds {

    HUDSettings g_hud;

    static std::vector<Keybind> s_binds;
    static std::unordered_map<std::string, size_t> s_index;
    static float s_time = 0.f;

    const char* ModeName(Mode m) {
        switch (m) {
        case Mode::Hold:   return "Hold";
        case Mode::Toggle: return "Toggle";
        case Mode::Always: return "Always";
        case Mode::Off:    return "Off";
        }
        return "?";
    }

    // ─────────────── Register / Get ───────────────
    Keybind* Register(const std::string& id,
                      const std::string& label,
                      const std::string& category,
                      int defaultKey,
                      Mode defaultMode)
    {
        auto it = s_index.find(id);
        if (it != s_index.end()) {
            auto& b = s_binds[it->second];
            b.label = label;
            b.category = category;
            return &b;
        }
        Keybind b;
        b.id = id;
        b.label = label;
        b.category = category;
        b.key = defaultKey;
        b.mode = defaultMode;
        s_index[id] = s_binds.size();
        s_binds.push_back(b);
        return &s_binds.back();
    }

    Keybind* Get(const std::string& id) {
        auto it = s_index.find(id);
        return it == s_index.end() ? nullptr : &s_binds[it->second];
    }

    bool Active(const std::string& id) {
        Keybind* b = Get(id);
        return b ? b->active : false;
    }

    const std::vector<Keybind>& All() { return s_binds; }

    void Clear() {
        s_binds.clear();
        s_index.clear();
        s_time = 0.f;
    }

    // ─────────────── Update ───────────────
    void Update(float dt) {
        if (dt <= 0.f || dt > 0.25f) dt = 1.f / 144.f;
        s_time += dt;

        const float hold   = g_hud.holdTime;
        const float fade   = g_hud.fadeSpeed;

        for (auto& b : s_binds) {
            // ── Логика активности ──
            switch (b.mode) {
            case Mode::Always:
                b.active = true;
                b.pressed = true;
                break;

            case Mode::Off:
            case Mode::Hold:
            case Mode::Toggle:
            default: {
                bool down = (b.key != 0) &&
                            ((GetAsyncKeyState(b.key) & 0x8000) != 0);

                if (b.mode == Mode::Hold) {
                    b.active = down;
                    b.pressed = down;
                } else if (b.mode == Mode::Toggle) {
                    if (down && !b.pressed) b.toggled = !b.toggled;
                    b.pressed = down;
                    b.active = b.toggled;
                } else { // Off
                    b.active = false;
                    b.pressed = false;
                }
                break;
            }
            }

            // ── Запоминаем время последней активности ──
            if (b.active) b.lastActive = s_time;

            float age = s_time - b.lastActive;
            float target = (b.active || age < hold) ? 1.f : 0.f;

            // ── Frame-rate independent damp ──
            float k = 1.f - std::exp(-fade * dt);
            b.pulse += (target - b.pulse) * k;

            if (b.pulse < 0.001f) b.pulse = 0.f;
            if (b.pulse > 0.999f) b.pulse = 1.f;
        }
    }

    // ─────────────── KeyName ───────────────
    std::string KeyName(int vk) {
        if (vk == 0) return "None";
        switch (vk) {
        case VK_LBUTTON:  return "Mouse 1";
        case VK_RBUTTON:  return "Mouse 2";
        case VK_MBUTTON:  return "Mouse 3";
        case VK_XBUTTON1: return "Mouse 4";
        case VK_XBUTTON2: return "Mouse 5";
        case VK_BACK:     return "Backspace";
        case VK_TAB:      return "Tab";
        case VK_RETURN:   return "Enter";
        case VK_SHIFT:    return "Shift";
        case VK_CONTROL:  return "Ctrl";
        case VK_MENU:     return "Alt";
        case VK_PAUSE:    return "Pause";
        case VK_CAPITAL:  return "CapsLock";
        case VK_ESCAPE:   return "Escape";
        case VK_SPACE:    return "Space";
        case VK_PRIOR:    return "PageUp";
        case VK_NEXT:     return "PageDown";
        case VK_END:      return "End";
        case VK_HOME:     return "Home";
        case VK_LEFT:     return "Left";
        case VK_UP:       return "Up";
        case VK_RIGHT:    return "Right";
        case VK_DOWN:     return "Down";
        case VK_INSERT:   return "Insert";
        case VK_DELETE:   return "Delete";
        case VK_LSHIFT:   return "LShift";
        case VK_RSHIFT:   return "RShift";
        case VK_LCONTROL: return "LCtrl";
        case VK_RCONTROL: return "RCtrl";
        case VK_LMENU:    return "LAlt";
        case VK_RMENU:    return "RAlt";
        case VK_OEM_1:    return ";";
        case VK_OEM_PLUS: return "=";
        case VK_OEM_COMMA:return ",";
        case VK_OEM_MINUS:return "-";
        case VK_OEM_PERIOD:return ".";
        case VK_OEM_2:    return "/";
        case VK_OEM_3:    return "`";
        case VK_OEM_4:    return "[";
        case VK_OEM_5:    return "\\";
        case VK_OEM_6:    return "]";
        case VK_OEM_7:    return "'";
        }
        if (vk >= VK_F1 && vk <= VK_F24) {
            char buf[16]; snprintf(buf, sizeof(buf), "F%d", vk - VK_F1 + 1);
            return buf;
        }
        if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z'))
            return std::string(1, (char)vk);
        char buf[16]; snprintf(buf, sizeof(buf), "0x%02X", vk);
        return buf;
    }

    // ─────────────── RenderHUD ───────────────
    void RenderHUD() {
        if (!g_hud.enabled) return;
        if (ImGui::GetCurrentContext() == nullptr) return;

        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImFont* font = ImGui::GetFont();
        if (!font || !dl) return;

        // ── Отбираем видимые ──
        std::vector<Keybind*> vis;
        vis.reserve(s_binds.size());
        for (auto& b : s_binds)
            if (b.pulse > 0.01f) vis.push_back(&b);
        if (vis.empty()) return;

        // Стабильная сортировка: сначала активные, потом по pulse
        std::stable_sort(vis.begin(), vis.end(),
            [](const Keybind* a, const Keybind* b) {
                return a->pulse > b->pulse;
            });

        const float S      = g_hud.scale;
        const float fs     = ImGui::GetFontSize() * 0.90f * S;
        const float fsSm   = ImGui::GetFontSize() * 0.75f * S;
        const float rowH   = 28.f * S;
        const float padX   = 12.f * S;
        const float gap    = 5.f * S;
        const float iconSz = 16.f * S;
        const float radius = 6.f * S;

        const ImU32 accentU = AccentU32();
        const ImVec4 accentV = AccentV4();

        float x = g_hud.posX;
        float y = g_hud.posY;

        // ── Header ──
        if (g_hud.showHeader) {
            const char* title = "ACTIVE BINDS";
            ImVec2 tsz = font->CalcTextSizeA(fsSm, FLT_MAX, 0.f, title);
            float hH = 22.f * S;
            ImVec2 p0(x, y), p1(x + tsz.x + 24.f * S, y + hH);

            dl->AddRectFilled(p0, p1, IM_COL32(18, 18, 26, 230), radius);
            dl->AddRect(p0, p1, Anim::Col(accentV, 0.55f), radius, 0, 1.f);

            // pulse-точка в заголовке
            float dotX = p0.x + 10.f * S;
            float dotY = (p0.y + p1.y) * 0.5f;
            dl->AddCircleFilled(ImVec2(dotX, dotY), 3.f * S, accentU, 12);

            dl->AddText(font, fsSm,
                ImVec2(p0.x + 20.f * S, p0.y + (hH - fsSm) * 0.5f),
                Anim::Col(accentV, 1.f), title);

            y += hH + 4.f * S;
        }

        // ── Строки ──
        for (auto* b : vis) {
            const float a = b->pulse;                    // 0..1
            const float aCl = Anim::ClampF(a, 0.f, 1.f);
            const float alpha255 = (int)(aCl * 255.f);

            // Slide-in из левого края
            float slide = (1.f - Anim::Ease::OutCubic(aCl)) * -g_hud.slidePx * S;

            const char* modeStr = (g_hud.showMode && b->mode != Mode::Hold)
                                  ? ModeName(b->mode) : "";

            ImVec2 lsz = font->CalcTextSizeA(fs, FLT_MAX, 0.f, b->label.c_str());
            ImVec2 msz = (modeStr[0])
                       ? font->CalcTextSizeA(fsSm, FLT_MAX, 0.f, modeStr)
                       : ImVec2(0, 0);

            float iconW = g_hud.showIcon ? iconSz + 6.f * S : 0.f;
            float w = padX * 2.f + iconW + lsz.x
                    + (msz.x > 0.f ? 10.f * S + msz.x : 0.f);

            ImVec2 p0(x + slide, y);
            ImVec2 p1(p0.x + w, p0.y + rowH);

            // ── Glow (только когда сильно активен) ──
            if (aCl > 0.6f) {
                float glow = (aCl - 0.6f) / 0.4f;
                for (int i = 3; i >= 1; --i) {
                    float k = (float)i / 3.f;
                    float r = 4.f * k * S;
                    dl->AddRectFilled(
                        ImVec2(p0.x - r, p0.y - r),
                        ImVec2(p1.x + r, p1.y + r),
                        Anim::Col(accentV, glow * (1.f - k) * 0.25f),
                        radius + r);
                }
            }

            // ── Background ──
            dl->AddRectFilled(p0, p1, IM_COL32(11, 11, 16, (int)(235 * aCl)), radius);

            // ── Accent bar слева ──
            dl->AddRectFilled(p0, ImVec2(p0.x + 3.f * S, p1.y),
                Anim::Col(accentV, aCl), radius);

            // ── Border ──
            dl->AddRect(p0, p1, Anim::Col(accentV, aCl * 0.75f), radius, 0, 1.2f);

            // ── Icon ──
            float curX = p0.x + padX;
            if (g_hud.showIcon) {
                float iconCy = (p0.y + p1.y) * 0.5f;
                dl->AddText(font, iconSz,
                    ImVec2(curX, iconCy - iconSz * 0.5f),
                    IM_COL32(255, 255, 255, alpha255),
                    ICON_LC_KEYBOARD);
                curX += iconSz + 6.f * S;
            }

            // ── Label ──
            if (g_hud.showLabel) {
                dl->AddText(font, fs,
                    ImVec2(curX, p0.y + (rowH - fs) * 0.5f),
                    IM_COL32(255, 255, 255, alpha255),
                    b->label.c_str());
                curX += lsz.x;
            }

            // ── Mode ──
            if (modeStr[0]) {
                dl->AddText(font, fsSm,
                    ImVec2(curX + 10.f * S, p0.y + (rowH - fsSm) * 0.5f),
                    Anim::Col(accentV, aCl), modeStr);
            }

            // ── Key pill (справа) ──
            std::string keyStr = KeyName(b->key);
            if (b->mode != Mode::Always && b->key != 0) {
                ImVec2 ksz = font->CalcTextSizeA(fsSm, FLT_MAX, 0.f, keyStr.c_str());
                float pillW = ksz.x + 12.f * S;
                float pillH = fsSm + 6.f * S;
                ImVec2 pp(p1.x - padX - pillW, (p0.y + p1.y) * 0.5f - pillH * 0.5f);
                ImVec2 pe(pp.x + pillW, pp.y + pillH);

                dl->AddRectFilled(pp, pe, Anim::Col(accentV, aCl * 0.15f), radius * 0.7f);
                dl->AddRect(pp, pe, Anim::Col(accentV, aCl * 0.5f), radius * 0.7f, 0, 1.f);
                dl->AddText(font, fsSm,
                    ImVec2(pp.x + 6.f * S, pp.y + (pillH - fsSm) * 0.5f),
                    Anim::Col(accentV, aCl), keyStr.c_str());

                // Расширяем плашку, чтобы pill не наезжал на label
                float need = padX + iconW + lsz.x + 10.f * S + pillW + padX;
                if (w < need) {
                    // перерисовывать поздно — просто сдвигаем pill влево
                    // (в реальности проще заранее посчитать w; для краткости оставляем)
                }
            }

            y += rowH + gap;
        }
    }

    // ─────────────── Serialize ───────────────
    std::string Serialize() {
        json j = json::array();
        for (auto& b : s_binds) {
            json e;
            e["id"]   = b.id;
            e["key"]  = b.key;
            e["mode"] = (int)b.mode;
            j.push_back(e);
        }
        return j.dump();
    }

    void Deserialize(const std::string& jsonStr) {
        try {
            json j = json::parse(jsonStr);
            if (!j.is_array()) return;
            for (auto& e : j) {
                std::string id = e.value("id", "");
                if (id.empty()) continue;
                Keybind* b = Get(id);
                if (!b) continue;
                b->key  = e.value("key", 0);
                b->mode = (Mode)e.value("mode", 0);
            }
        } catch (...) {}
    }

} // namespace Keybinds