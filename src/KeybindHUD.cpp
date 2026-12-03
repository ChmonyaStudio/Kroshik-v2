#include "KeybindHUD.h"
#include "Menu.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <Windows.h>
#include <cmath>
#include <string>
#include <algorithm>

namespace Menu {
    namespace KeybindHUD {

        bool  enabled = true;
        int   showMode = 0;
        float posX = 24.f;
        float posY = 180.f;
        float scale = 1.f;
        bool  showGlow = true;
        bool  showTime = true;
        bool  showIcons = true;
        float accentR = 1.0f, accentG = 0.62f, accentB = 0.18f;
        bool  useMenuAccent = true;

        // ─── Категории для цветовой кодировки ───
        enum Cat { CAT_RAGE, CAT_AA, CAT_LEGIT, CAT_MISC, CAT_COUNT };
        static const ImVec4 s_catColor[CAT_COUNT] = {
            ImVec4(0.95f, 0.30f, 0.35f, 1.f),  // rage - красный
            ImVec4(0.55f, 0.75f, 1.00f, 1.f),  // aa   - голубой
            ImVec4(0.30f, 0.90f, 0.55f, 1.f),  // legit- зелёный
            ImVec4(0.95f, 0.80f, 0.35f, 1.f),  // misc - жёлтый
        };

        struct BindDef {
            const char* label;
            int* key;
            Cat         cat;
            bool        isToggle; // true = toggle, false = hold
        };

        static BindDef s_binds[] = {
            { "Aim Key",       &HvH::AimKey,         CAT_RAGE,  false },
            { "Trigger",       &Legit::TriggerKey,   CAT_LEGIT, false },
            { "Edge Jump",     &Misc::EdgeJumpKey,   CAT_MISC,  true },
            { "Third Person",  &Misc::ThirdPersonKey,CAT_MISC,  true },
            { "Fake Duck",     &AntiAim::FakeDuckKey,CAT_AA,    false },
            { "Auto Peek",     &HvH::AutoPeekKey,    CAT_RAGE,  false },
        };
        static const int s_bindCount = (int)(sizeof(s_binds) / sizeof(s_binds[0]));
        static const int MAX_HUD = 16;

        struct State {
            float anim = 0.f;   // 0..1 плавность
            float lastActive = -100.f;
            float pressTime = 0.f;   // сколько удерживается сейчас
            bool  wasActive = false;
        };
        static State s_state[MAX_HUD];
        static float s_time = 0.f;

        constexpr float HOLD_TIME = 0.45f;
        constexpr float FADE_SPEED = 11.f;

        // ─── Кэш имён клавиш (не пересчитывать каждый кадр) ───
        struct KeyCache { int vk; char name[24]; };
        static KeyCache s_keyCache[16];
        static int s_keyCacheCount = 0;

        static const char* GetKeyNameCached(int vk) {
            for (int i = 0; i < s_keyCacheCount; i++)
                if (s_keyCache[i].vk == vk) return s_keyCache[i].name;
            if (s_keyCacheCount >= 16) return "???";

            char* out = s_keyCache[s_keyCacheCount].name;
            s_keyCache[s_keyCacheCount].vk = vk;
            s_keyCacheCount++;

            if (vk == 0) { strcpy_s(out, 24, "None"); return out; }
            if (vk == 1) { strcpy_s(out, 24, "LMB");  return out; }
            if (vk == 2) { strcpy_s(out, 24, "RMB");  return out; }
            if (vk == 4) { strcpy_s(out, 24, "MMB");  return out; }
            if (vk == 5) { strcpy_s(out, 24, "X1");   return out; }
            if (vk == 6) { strcpy_s(out, 24, "X2");   return out; }

            char buf[24];
            UINT scan = MapVirtualKeyA(vk, MAPVK_VK_TO_VSC);
            if (scan != 0) {
                LONG lParam = (scan << 16) | 1;
                if (GetKeyNameTextA(lParam, buf, sizeof(buf)) > 0) {
                    strcpy_s(out, 24, buf);
                    return out;
                }
            }
            if (vk >= 'A' && vk <= 'Z') { out[0] = (char)vk; out[1] = 0; return out; }
            if (vk >= '0' && vk <= '9') { out[0] = (char)vk; out[1] = 0; return out; }
            snprintf(out, 24, "0x%X", vk);
            return out;
        }

        static inline ImVec4 GetAccent() {
            if (useMenuAccent) {
                return ImVec4(Menu::UI::accent[0], Menu::UI::accent[1],
                    Menu::UI::accent[2], 1.f);
            }
            return ImVec4(accentR, accentG, accentB, 1.f);
        }

        // ─── UPDATE ───
        void Update(float dt) {
            if (dt <= 0.f || dt > 0.1f) dt = 1.f / 144.f;
            s_time += dt;

            if (!enabled) {
                for (int i = 0; i < MAX_HUD; i++) {
                    s_state[i].anim = ImMax(0.f, s_state[i].anim - FADE_SPEED * dt);
                    s_state[i].wasActive = false;
                }
                return;
            }

            for (int i = 0; i < s_bindCount && i < MAX_HUD; i++) {
                auto& st = s_state[i];
                int k = *s_binds[i].key;
                bool pressed = (k != 0) && ((GetAsyncKeyState(k) & 0x8000) != 0);

                if (pressed) {
                    if (!st.wasActive) { st.pressTime = 0.f; }
                    st.pressTime += dt;
                    st.lastActive = s_time;
                    st.wasActive = true;
                }
                else {
                    st.wasActive = false;
                }

                float age = s_time - st.lastActive;
                float target = (pressed || age < HOLD_TIME) ? 1.f : 0.f;
                st.anim += (target - st.anim) * ImMin(1.f, FADE_SPEED * dt);
                if (st.anim < 0.002f) st.anim = 0.f;
                if (st.anim > 0.998f) st.anim = 1.f;
            }
        }

        // ─── Glow: многослойное свечение ───
        static void DrawGlow(ImDrawList* dl, ImVec2 p, ImVec2 e,
            const ImVec4& color, float alpha, float radius) {
            const float layers = 3.f;
            for (int i = (int)layers; i >= 1; i--) {
                float grow = i * 3.f;
                float a = alpha * (0.18f / i);
                ImU32 c = ImGui::ColorConvertFloat4ToU32(
                    ImVec4(color.x, color.y, color.z, a));
                dl->AddRectFilled(ImVec2(p.x - grow, p.y - grow),
                    ImVec2(e.x + grow, e.y + grow),
                    c, radius + grow, 0.f);
            }
        }

        // ─── RENDER ───
        void Render() {
            if (!enabled) return;
            if (Menu::IsOpen()) return; // не мешать меню

            ImDrawList* dl = ImGui::GetForegroundDrawList();
            const ImVec4 accent = GetAccent();

            const float ROW_H = 30.f * scale;
            const float GAP = 7.f * scale;
            const float PAD = 12.f * scale;
            const float FS = 12.f * scale;
            const float RADIUS = 7.f * scale;

            // 1. Отфильтровать видимые бинды по режиму
            int visible[MAX_HUD]; int visCount = 0;
            for (int i = 0; i < s_bindCount && i < MAX_HUD; i++) {
                auto& st = s_state[i];
                bool show = false;
                switch ((ShowMode)showMode) {
                case ShowMode::ActiveOnly: show = st.anim > 0.02f; break;
                case ShowMode::AllBinds:   show = *s_binds[i].key != 0; break;
                case ShowMode::PressedNow: show = st.wasActive; break;
                }
                if (show) visible[visCount++] = i;
            }
            if (visCount == 0) return;

            // 2. Максимальная ширина (выровнять все плашки)
            float maxW = 0.f;
            for (int v = 0; v < visCount; v++) {
                int i = visible[v];
                const char* kn = GetKeyNameCached(*s_binds[i].key);
                ImVec2 lsz = ImGui::CalcTextSize(s_binds[i].label);
                ImVec2 ksz = ImGui::CalcTextSize(kn);
                float iconW = showIcons ? (18.f * scale) : 0.f;
                float w = PAD * 2.f + iconW + lsz.x + 14.f * scale + ksz.x + PAD + 6.f * scale;
                if (w > maxW) maxW = w;
            }

            float y = posY;
            for (int v = 0; v < visCount; v++) {
                int i = visible[v];
                auto& st = s_state[i];
                float a = st.anim;
                if (a <= 0.02f && (ShowMode)showMode != ShowMode::AllBinds) continue;

                float ease = 1.f - ImPow(1.f - a, 3.f); // OutCubic
                float slideX = (1.f - ease) * -22.f;
                float sc = 0.92f + 0.08f * ease;

                const char* kn = GetKeyNameCached(*s_binds[i].key);
                ImVec2 lsz = ImGui::CalcTextSize(s_binds[i].label);
                ImVec2 ksz = ImGui::CalcTextSize(kn);

                ImVec2 p(posX + slideX, y);
                ImVec2 e(p.x + maxW, p.y + ROW_H);

                // scale вокруг центра
                if (sc < 0.995f) {
                    float cx = p.x + maxW * 0.5f, cy = p.y + ROW_H * 0.5f;
                    p.x = cx - maxW * 0.5f * sc; p.y = cy - ROW_H * 0.5f * sc;
                    e.x = cx + maxW * 0.5f * sc; e.y = cy + ROW_H * 0.5f * sc;
                }

                const ImVec4 catCol = s_catColor[s_binds[i].cat];
                bool active = st.wasActive;

                // ── Glow ──
                if (showGlow) {
                    float pulse = active ? (0.7f + 0.3f * sinf(s_time * 6.f)) : 0.4f;
                    DrawGlow(dl, p, e, catCol, a * pulse, RADIUS);
                }

                // ── Тень ──
                dl->AddRectFilled(ImVec2(p.x + 2, p.y + 3), ImVec2(e.x + 2, e.y + 3),
                    ImGui::ColorConvertFloat4ToU32(ImVec4(0, 0, 0, 0.35f * a)), RADIUS);

                // ── Фон: вертикальный градиент (тёмный → чуть светлее) ──
                ImU32 bgTop = ImGui::ColorConvertFloat4ToU32(ImVec4(0.09f, 0.09f, 0.12f, 0.92f * a));
                ImU32 bgBot = ImGui::ColorConvertFloat4ToU32(ImVec4(0.05f, 0.05f, 0.07f, 0.92f * a));
                dl->AddRectFilledMultiColor(p, e, bgTop, bgTop, bgBot, bgBot);

                // ── Акцентный бар слева (пульсирует при активном) ──
                float barW = 3.5f * scale;
                float barAlpha = active ? (0.85f + 0.15f * sinf(s_time * 7.f)) : 0.7f;
                ImU32 barCol = ImGui::ColorConvertFloat4ToU32(
                    ImVec4(catCol.x, catCol.y, catCol.z, barAlpha * a));
                dl->AddRectFilled(p, ImVec2(p.x + barW, e.y), barCol, RADIUS,
                    ImDrawFlags_RoundCornersLeft);

                // ── Верхняя линия-хайлайт (стекло) ──
                ImU32 hi = ImGui::ColorConvertFloat4ToU32(ImVec4(1, 1, 1, 0.06f * a));
                dl->AddRectFilled(ImVec2(p.x + 1, p.y + 1), ImVec2(e.x - 1, p.y + 2), hi, RADIUS);

                // ── Контур ──
                ImU32 border = ImGui::ColorConvertFloat4ToU32(
                    ImVec4(catCol.x, catCol.y, catCol.z, (active ? 0.45f : 0.22f) * a));
                dl->AddRect(p, e, border, RADIUS, 0, 1.f);

                float drawX = p.x + PAD;
                float drawY = p.y + (ROW_H - FS) * 0.5f;

                // ── Иконка режима (toggle = кружок, hold = квадрат) ──
                if (showIcons) {
                    float cx = drawX + 8.f * scale;
                    float cy = p.y + ROW_H * 0.5f;
                    ImU32 ic = ImGui::ColorConvertFloat4ToU32(
                        ImVec4(catCol.x, catCol.y, catCol.z, 0.9f * a));
                    if (s_binds[i].isToggle) {
                        dl->AddCircle(ImVec2(cx, cy), 4.5f * scale, ic, 12, 1.3f);
                        if (active) dl->AddCircleFilled(ImVec2(cx, cy), 2.f * scale, ic);
                    }
                    else {
                        dl->AddRect(ImVec2(cx - 4.f * scale, cy - 4.f * scale),
                            ImVec2(cx + 4.f * scale, cy + 4.f * scale), ic, 1.5f, 0, 1.3f);
                        if (active) dl->AddRectFilled(ImVec2(cx - 2.f * scale, cy - 2.f * scale),
                            ImVec2(cx + 2.f * scale, cy + 2.f * scale), ic, 1.f);
                    }
                    drawX += 18.f * scale;
                }

                // ── Label ──
                ImU32 txtCol = ImGui::ColorConvertFloat4ToU32(
                    ImVec4(0.92f, 0.92f, 0.95f, (active ? 1.0f : 0.75f) * a));
                dl->AddText(ImGui::GetFont(), FS, ImVec2(drawX, drawY), txtCol, s_binds[i].label);
                drawX += lsz.x + 14.f * scale;

                // ── 3D-клавиша ──
                float pillW = ksz.x + 14.f * scale;
                float pillH = FS + 8.f * scale;
                ImVec2 pp(e.x - PAD - pillW, p.y + (ROW_H - pillH) * 0.5f);
                ImVec2 pe(pp.x + pillW, pp.y + pillH);
                float pr = 4.f * scale;

                // тень клавиши
                dl->AddRectFilled(ImVec2(pp.x, pp.y + 2), ImVec2(pe.x, pe.y + 2),
                    ImGui::ColorConvertFloat4ToU32(ImVec4(0, 0, 0, 0.5f * a)), pr);
                // корпус клавиши (градиент)
                ImU32 kTop = ImGui::ColorConvertFloat4ToU32(
                    ImVec4(0.18f, 0.18f, 0.22f, 0.95f * a));
                ImU32 kBot = ImGui::ColorConvertFloat4ToU32(
                    ImVec4(0.10f, 0.10f, 0.13f, 0.95f * a));
                dl->AddRectFilledMultiColor(pp, pe, kTop, kTop, kBot, kBot);
                // блик сверху
                dl->AddRectFilled(pp, ImVec2(pe.x, pp.y + 1.5f * scale),
                    ImGui::ColorConvertFloat4ToU32(ImVec4(1, 1, 1, 0.10f * a)), pr,
                    ImDrawFlags_RoundCornersTop);
                // контур клавиши (акцентный при активном)
                ImU32 kBorder = active
                    ? ImGui::ColorConvertFloat4ToU32(ImVec4(catCol.x, catCol.y, catCol.z, 0.8f * a))
                    : ImGui::ColorConvertFloat4ToU32(ImVec4(0.4f, 0.4f, 0.45f, 0.5f * a));
                dl->AddRect(pp, pe, kBorder, pr, 0, 1.f);
                // текст клавиши
                ImU32 kText = ImGui::ColorConvertFloat4ToU32(
                    ImVec4(1, 1, 1, (active ? 1.f : 0.85f) * a));
                dl->AddText(ImGui::GetFont(), FS,
                    ImVec2(pp.x + 7.f * scale, pp.y + 4.f * scale), kText, kn);

                // ── Индикатор удержания (тонкая полоса снизу) ──
                if (showTime && active && s_binds[i].isToggle == false) {
                    float fill = ImClamp(s_state[i].pressTime / 10.f, 0.f, 1.f);
                    if (fill > 0.01f) {
                        float barH = 2.f * scale;
                        dl->AddRectFilled(ImVec2(p.x + barW + 2, e.y - barH - 1),
                            ImVec2(p.x + barW + 2 + (e.x - p.x - barW - 4) * fill, e.y - 1),
                            ImGui::ColorConvertFloat4ToU32(
                                ImVec4(catCol.x, catCol.y, catCol.z, 0.6f * a)),
                            1.f);
                    }
                }

                y += ROW_H + GAP;
            }
        }

        // ─── Круг DT (отдельно, можно вызывать из Render при желании) ───
        void DrawDTIndicator() {
            if (!enabled) return;
            // Чтение DT через штатные поля Menu — интеграция с твоим проектом
            // Если в Menu есть переменная DT charge — используй её.
            // Здесь оставлен хук для твоего DT-модуля.
        }

    } // namespace KeybindHUD
} // namespace Menu