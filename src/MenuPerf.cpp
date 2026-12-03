// MenuPerf.cpp — Kroshik v5 · premium FPS chip with sparkline
#include "MenuPerf.h"
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuWidgets.h"
#include "MenuIcons.h"
#include <cstdio>
#include <cmath>

namespace Menu {
    namespace Perf {

        using namespace Style;
        using namespace W;

        static float s_fps = 0.f;
        static float s_frameMs = 0.f;
        static float s_smoothFps = 0.f;
        static float s_smoothMs = 0.f;
        static float s_buf[120] = {};
        static int   s_bufIdx = 0;
        static int   s_count = 0;

        void Tick() {
            ImGuiIO& io = ImGui::GetIO();
            float fps = io.Framerate;
            if (!(fps > 0.f) || fps > 2000.f) fps = 1.f / 0.016f;
            float ms = 1000.f / fps;
            s_fps = fps;
            s_frameMs = ms;

            if (s_smoothFps <= 0.f) s_smoothFps = fps;
            if (s_smoothMs <= 0.f) s_smoothMs = ms;
            float dt = io.DeltaTime;
            if (dt <= 0.f || dt > 0.1f) dt = 1.f / 144.f;
            float t = 1.f - expf(-10.f * dt);
            s_smoothFps += (fps - s_smoothFps) * t;
            s_smoothMs += (ms - s_smoothMs) * t;

            s_buf[s_bufIdx] = fps;
            s_bufIdx = (s_bufIdx + 1) % 120;
            if (s_count < 120) ++s_count;
        }

        float GetFPS() { return s_smoothFps; }
        float GetFrameMs() { return s_smoothMs; }

        void Render() {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();
            const float H = 18.f;
            const float PAD = 10.f;
            const float SPARK_W = 36.f;
            const float DOT = 5.f;

            char fpsTxt[32];
            snprintf(fpsTxt, sizeof(fpsTxt), "%.0f", s_smoothFps);
            char msTxt[32];
            snprintf(msTxt, sizeof(msTxt), "%.1f ms", s_smoothMs);

            float fpsW = CalcText(F_Semi(), 10.f, fpsTxt).x;
            float fpsSuffixW = CalcText(F_Medium(), 10.f, " FPS").x;
            float msW = CalcText(F_Small(), 10.f, msTxt).x;

            float pillW = PAD + DOT + 6.f + SPARK_W + 8.f +
                fpsW + fpsSuffixW + 10.f + msW + PAD;
            ImVec2 pmin(p.x, p.y);
            ImVec2 pmax(p.x + pillW, p.y + H);

            ImU32 col = Col::F4(COLOR_SUCCESS);
            if (s_smoothFps < 60.f) col = Col::F4(COLOR_WARNING);
            if (s_smoothFps < 30.f) col = Col::F4(COLOR_DANGER);

            // pill
            dl->AddRectFilled(pmin, pmax, IM_COL32(255, 255, 255, 7), 5.f);
            dl->AddRect(pmin, pmax, IM_COL32(255, 255, 255, 10), 5.f, 0, 1.f);

            // status dot with soft halo
            ImVec2 dot(pmin.x + PAD + DOT * 0.5f, pmin.y + H * 0.5f);
            dl->AddCircleFilled(dot, DOT * 0.5f + 2.5f,
                Col::A(col, 35), 12);
            dl->AddCircleFilled(dot, DOT * 0.5f, col, 12);

            // sparkline
            float sx0 = pmin.x + PAD + DOT + 6.f;
            float sx1 = sx0 + SPARK_W;
            float sy0 = pmin.y + 4.5f;
            float sy1 = pmin.y + H - 4.5f;
            float mid = (sy0 + sy1) * 0.5f;

            if (s_count >= 8) {
                const int N = 28;
                ImVec2 prev;
                for (int i = 0; i < N; ++i) {
                    int idx = (s_bufIdx - N + i + 120 * 2) % 120;
                    float v = s_buf[idx];
                    float norm = Anim::Clamp01(v / 240.f);
                    ImVec2 pt(sx0 + (sx1 - sx0) * (float)i / (float)(N - 1),
                        sy1 - (sy1 - sy0) * norm);
                    if (i > 0) {
                        dl->AddLine(prev, pt, Col::A(col, 120), 1.f);
                    }
                    prev = pt;
                }
                // live tip
                dl->AddCircleFilled(prev, 1.8f, Col::A(col, 230), 8);
            }
            else {
                dl->AddLine(ImVec2(sx0, mid), ImVec2(sx1, mid),
                    IM_COL32(255, 255, 255, 18), 1.f);
            }

            // numbers
            float tx = sx1 + 8.f;
            Text(F_Semi(), 10.f, ImVec2(tx, pmin.y + (H - 10.f) * 0.5f),
                Col::F4(TEXT_PRIMARY), fpsTxt);
            tx += fpsW;
            Text(F_Medium(), 10.f, ImVec2(tx, pmin.y + (H - 10.f) * 0.5f),
                Col::F4(TEXT_MUTED), " FPS");
            tx += fpsSuffixW + 10.f;
            Text(F_Small(), 10.f, ImVec2(tx, pmin.y + (H - 10.f) * 0.5f),
                Col::F4(TEXT_MUTED), msTxt);

            ImGui::Dummy(ImVec2(pillW, H));
        }

    } // namespace Perf
} // namespace Menu
