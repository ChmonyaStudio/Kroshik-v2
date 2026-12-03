// Watermark.cpp — Kroshik v6 · Aurora Glass
// Premium overlay badge drawn entirely through ImGui's foreground draw list.
// No windows, no input, no gameplay interaction: this is pure presentation.
//
// Layout:  [accent spine] [avatar] Name  [PLAN] | CFG default | TIME 14:32 |
//          UP 1h 02m | FPS 144 |||| | PING 42 ms | SRV EU-W | chips
//
// The API is unchanged from v3, so Menu.cpp / MenuPages.h keep working.

#include "Watermark.h"
#include "Menu.h"
#include "MenuStyle.h"
#include "MenuAnim.h"
#include "MenuLang.h"
#include "MenuIcons.h"
#include "Keybinds.h"
#include "steam_login.h"

#include "imgui/imgui.h"
#include <Windows.h>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace Watermark {

    using namespace Menu::Style;
    using Menu::Anim::MulAlpha;
    using Menu::Lang::T;

    // Both `T("key")` and `Lang::T("key")` are used below; the alias keeps the
    // qualified spelling valid without pulling the whole Language namespace in.
    namespace Lang = Menu::Lang;

    // ═══════════════════════════════════════════════════════════════
    //  STATE
    // ═══════════════════════════════════════════════════════════════
    static bool  s_enabled = true;
    static float s_anim = 0.f;
    static char  s_configName[64] = "default";

    // ── settings mirrored from Menu.cpp (ApplySettings is called per frame)
    static bool  s_showAvatar = true;
    static bool  s_showName = true;
    static bool  s_showConfig = true;
    static bool  s_showTime = true;
    static bool  s_showUptime = true;
    static bool  s_showPing = true;
    static bool  s_showServer = true;
    static bool  s_showFps = true;
    static bool  s_showSteamId = false;
    static bool  s_showFeatures = true;
    static float s_scale = 1.f;
    static int   s_padding = 8;
    static int   s_rounding = 6;
    static bool  s_gradient = true;
    static bool  s_glow = true;
    static bool  s_shimmer = true;

    static ULONGLONG s_startTick = 0;

    // ── FPS history for the mini sparkline
    static const int kFpsBars = 22;
    static float s_fpsBars[kFpsBars] = {};
    static int   s_fpsCount = 0;
    static float s_fpsAccum = 0.f;

    static float Clampf(float v, float lo, float hi) {
        return Menu::Anim::Clamp(v, lo, hi);
    }

    // ═══════════════════════════════════════════════════════════════
    //  LIFECYCLE
    // ═══════════════════════════════════════════════════════════════
    void Init() {
        s_startTick = GetTickCount64();
        s_fpsCount = 0;
        s_fpsAccum = 0.f;
        for (int i = 0; i < kFpsBars; ++i) s_fpsBars[i] = 0.f;
    }

    bool IsEnabled() { return s_enabled; }
    void SetEnabled(bool e) { s_enabled = e; }

    void SetConfigName(const char* name) {
        if (!name) return;
        strncpy_s(s_configName, sizeof(s_configName), name, _TRUNCATE);
    }
    const char* GetConfigName() { return s_configName; }

    void ApplySettings(bool enabled,
        bool showAvatar, bool showName, bool showConfig,
        bool showTime, bool showUptime, bool showPing, bool showServer,
        bool showFps, bool showSteamId, bool showFeatures,
        float scale, int padding, int rounding,
        bool gradient, bool glow, bool shimmer)
    {
        s_enabled = enabled;
        s_showAvatar = showAvatar; s_showName = showName;
        s_showConfig = showConfig; s_showTime = showTime;
        s_showUptime = showUptime; s_showPing = showPing;
        s_showServer = showServer; s_showFps = showFps;
        s_showSteamId = showSteamId; s_showFeatures = showFeatures;
        s_scale = scale;
        s_padding = padding;
        s_rounding = rounding;
        s_gradient = gradient;
        s_glow = glow;
        s_shimmer = shimmer;
    }

    void Update(float dt) {
        s_anim = Menu::Anim::Damp(s_anim, s_enabled ? 1.f : 0.f,
            Menu::Anim::Speed(), dt);
        if (s_anim < 0.004f) s_anim = 0.f;
        if (s_anim > 0.996f) s_anim = 1.f;

        // Sample the framerate at ~10 Hz so the sparkline stays readable
        // instead of jittering every single frame.
        s_fpsAccum += (dt > 0.f ? dt : 0.f);
        if (s_fpsAccum >= 0.10f) {
            s_fpsAccum = 0.f;
            for (int i = kFpsBars - 1; i > 0; --i)
                s_fpsBars[i] = s_fpsBars[i - 1];
            s_fpsBars[0] = ImGui::GetIO().Framerate;
            if (s_fpsCount < kFpsBars) ++s_fpsCount;
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  SMALL HELPERS
    // ═══════════════════════════════════════════════════════════════
    namespace {

        enum ItemKind { IT_VAL, IT_TEXT, IT_CHIP, IT_KEY };

        struct Item {
            ItemKind    kind = IT_VAL;
            char        label[24] = {};
            char        text[72] = {};
            float       w = 0.f;      // measured width
            float       spark = 0.f;  // reserved spark width (FPS only)
            ImU32       labelCol = 0;
            ImU32       textCol = 0;
            const char* icon = nullptr;
        };

        float MeasureW(ImFont* f, float size, const char* s) {
            if (!f || !s || !*s) return 0.f;
            return f->CalcTextSizeA(size, FLT_MAX, 0.f, s).x;
        }

        // Safe first glyph of a UTF-8 string (handles Cyrillic names).
        void FirstGlyph(const char* src, char out[8]) {
            out[0] = '?'; out[1] = 0;
            if (!src || !*src) return;

            unsigned char c0 = (unsigned char)src[0];
            if (c0 < 0x80) {
                out[0] = (char)((c0 >= 'a' && c0 <= 'z') ? c0 - 32 : c0);
                out[1] = 0;
                return;
            }

            int len = 1;
            if ((c0 & 0xE0) == 0xC0) len = 2;
            else if ((c0 & 0xF0) == 0xE0) len = 3;
            else if ((c0 & 0xF8) == 0xF0) len = 4;

            int avail = (int)strlen(src);
            if (len > avail) len = avail;
            if (len > 6) len = 6;
            if (len < 1) len = 1;
            memcpy(out, src, (size_t)len);
            out[len] = 0;
        }

        void ToUpperCopy(const char* src, char* dst, size_t cap) {
            if (!dst || cap == 0) return;
            size_t i = 0;
            for (; src && src[i] && i + 1 < cap; ++i) {
                char c = src[i];
                dst[i] = (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
            }
            dst[i] = 0;
        }

    } // namespace

    // ═══════════════════════════════════════════════════════════════
    //  RENDER
    // ═══════════════════════════════════════════════════════════════
    void Render() {
        if (s_anim <= 0.004f) return;
        if (!ImGui::GetCurrentContext()) return;

        ImGuiIO& io = ImGui::GetIO();
        if (io.DisplaySize.x < 1.f || io.DisplaySize.y < 1.f) return;

        ImDrawList* dl = ImGui::GetForegroundDrawList();
        if (!dl) return;

        const float a = Clampf(s_anim, 0.f, 1.f);
        const float sc = Clampf(s_scale, 0.5f, 2.5f);
        const float tNow = Menu::Anim::g_kit.time;

        // ── fonts ────────────────────────────────────────────────
        ImFont* fBody = Menu::Icons::Body();
        if (!fBody) fBody = ImGui::GetFont();
        if (!fBody) return;
        ImFont* fName = Menu::Icons::SemiBold();
        if (!fName) fName = fBody;
        ImFont* fSmall = Menu::Icons::Small();
        if (!fSmall) fSmall = fBody;

        const float FS_NAME = 12.0f * sc;
        const float FS_VAL = 10.5f * sc;
        const float FS_LAB = 8.0f * sc;
        const float FS_CHIP = 8.5f * sc;

        const float AV = 20.0f * sc;
        const float PAD = Clampf((float)s_padding, 2.f, 40.f) * sc;
        const float SEP = 9.0f * sc;
        const float H = Clampf(32.0f * sc, AV + 10.0f * sc, 64.0f * sc);
        const float SPARK_W = 26.0f * sc;

        // ── palette ──────────────────────────────────────────────
        const Menu::Style::Palette& pal = GetPalette(Menu::UI::theme);
        const ImU32 accent = U32(pal.accent);
        const ImU32 accentHot = U32(pal.accentHover);

        const ImU32 colLabel = MulAlpha(U32(TEXT_MUTED), a);
        const ImU32 colText = MulAlpha(U32(TEXT_PRIMARY), a);
        const ImU32 colAccent = MulAlpha(accent, a);
        const ImU32 colAccentSoft = MulAlpha(accentHot, a);

        // ═════════════════════════════════════════════════════════
        //  CONTENT MODEL — build + measure before anything is drawn
        // ═════════════════════════════════════════════════════════
        Item items[16];
        int n = 0;
        float contentW = 0.f;

        const float avatarGap = 8.0f * sc;
        const float leadW = s_showAvatar ? AV + avatarGap : 9.0f * sc;
        const float budget = io.DisplaySize.x - 12.f - leadW - PAD * 2.f;

        auto pushItem = [&](const Item& it) -> bool {
            const int cap = (int)(sizeof(items) / sizeof(items[0]));
            if (n >= cap) return false;
            float add = it.w + (n > 0 ? SEP : 0.f);
            if (contentW + add > budget) return false;
            items[n++] = it;
            contentW += add;
            return true;
        };

        auto pushVal = [&](const char* label, const char* value,
            float extra, ImU32 valueCol)
        {
            if (!label || !*label || !value || !*value) return;
            Item it;
            it.kind = IT_VAL;
            snprintf(it.label, sizeof(it.label), "%s", label);
            snprintf(it.text, sizeof(it.text), "%s", value);
            it.w = MeasureW(fSmall, FS_LAB, it.label) + 4.f * sc +
                MeasureW(fBody, FS_VAL, it.text) + extra;
            it.labelCol = colLabel;
            it.textCol = valueCol;
            it.spark = (extra > 0.f) ? extra : 0.f;
            pushItem(it);
        };

        auto pushValC = [&](const char* label, const char* value) {
            pushVal(label, value, 0.f, colText);
        };

        auto pushText = [&](const char* text) {
            if (!text || !*text) return;
            Item it;
            it.kind = IT_TEXT;
            snprintf(it.text, sizeof(it.text), "%s", text);
            it.w = MeasureW(fName, FS_NAME, it.text);
            it.textCol = colText;
            pushItem(it);
        };

        auto pushChip = [&](const char* text, const char* icon, ImU32 textCol) {
            if (!text || !*text) return;
            const char* useIcon = (icon && Menu::Icons::Icon(icon)) ? icon : nullptr;

            Item it;
            it.kind = IT_CHIP;
            snprintf(it.text, sizeof(it.text), "%s", text);
            it.w = MeasureW(fSmall, FS_CHIP, it.text) + 12.f * sc;
            if (useIcon) it.w += 8.5f * sc + 3.f * sc;
            it.textCol = textCol;
            it.icon = useIcon;
            pushItem(it);
        };

        // ── identity ─────────────────────────────────────────────
        if (s_showName) pushText(Menu::User::Name);

        if (Menu::User::Plan[0]) {
            char plan[24];
            ToUpperCopy(Menu::User::Plan, plan, sizeof(plan));
            pushChip(plan, "crown", colAccentSoft);
        }

        // ── config ───────────────────────────────────────────────
        if (s_showConfig) pushValC(Lang::T("wm.cfg"), s_configName);

        // ── clock ────────────────────────────────────────────────
        if (s_showTime) {
            time_t now = time(nullptr);
            struct tm lt = {};
            localtime_s(&lt, &now);
            char buf[16];
            snprintf(buf, sizeof(buf), "%02d:%02d", lt.tm_hour, lt.tm_min);
            pushValC(Lang::T("wm.time"), buf);
        }

        // ── uptime ───────────────────────────────────────────────
        if (s_showUptime) {
            unsigned long long up = (GetTickCount64() - s_startTick) / 1000ULL;
            unsigned mins = (unsigned)(up / 60ULL);
            unsigned hrs = mins / 60U;
            char buf[24];
            if (hrs > 0)
                snprintf(buf, sizeof(buf), "%uh %02um", hrs, mins % 60U);
            else
                snprintf(buf, sizeof(buf), "%um", mins);
            pushValC(Lang::T("wm.up"), buf);
        }

        // ── fps + sparkline ──────────────────────────────────────
        if (s_showFps) {
            float fps = io.Framerate;
            ImU32 col = MulAlpha(U32(COLOR_SUCCESS), a);
            if (fps < 60.f) col = MulAlpha(U32(COLOR_DANGER), a);
            else if (fps < 120.f) col = MulAlpha(U32(COLOR_WARNING), a);

            char buf[16];
            snprintf(buf, sizeof(buf), "%.0f", fps);
            pushVal(Lang::T("wm.fps"), buf, SPARK_W + 4.f * sc, col);
        }

        // ── ping / server (presentation stubs, same as v3) ───────
        if (s_showPing) pushVal(Lang::T("wm.ping"), "42 ms", 0.f,
            MulAlpha(U32(COLOR_SUCCESS), a));
        if (s_showServer) pushValC(Lang::T("wm.srv"), "EU-W");

        // ── steam id (real cached profile, if any) ──────────────
        if (s_showSteamId) {
            SteamLogin::PlayerSummary sum = SteamLogin::GetCachedSummary();
            if (sum.steamID64.size() >= 6) {
                char sid[24];
                snprintf(sid, sizeof(sid), "#%s",
                    sum.steamID64.c_str() + (sum.steamID64.size() - 6));
                pushValC(Lang::T("wm.steam"), sid);
            }
        }

        // ── active features ──────────────────────────────────────
        if (s_showFeatures) {
            struct Feat { bool on; const char* name; };
            const Feat feats[] = {
                { Menu::HvH::Enabled,     Lang::T("wm.feat.rage")  },
                { Menu::Legit::Enabled,   Lang::T("wm.feat.legit") },
                { Menu::ESP::Enabled,     Lang::T("wm.feat.esp")   },
                { Menu::AntiAim::Enabled, Lang::T("wm.feat.aa")    },
            };
            for (const Feat& f : feats)
                if (f.on) pushChip(f.name, nullptr, colAccent);
        }

        // ── active keybinds (wmShowBinds is read live from UI) ───
        if (Menu::UI::wmShowBinds) {
            int shown = 0;
            const std::vector<Keybinds::Keybind>& all = Keybinds::All();
            for (int i = 0; i < (int)all.size() && shown < 3; ++i) {
                const Keybinds::Keybind& b = all[i];
                if (!b.active || b.key == 0) continue;
                if (b.mode == Keybinds::Mode::Always) continue;

                std::string key = Keybinds::KeyName(b.key);
                Item it;
                it.kind = IT_KEY;
                snprintf(it.text, sizeof(it.text), "%s", key.c_str());
                it.w = MeasureW(fSmall, FS_CHIP, it.text) + 10.f * sc;
                it.textCol = colText;
                if (pushItem(it)) ++shown;
            }
        }

        if (n == 0 && !s_showAvatar) return;

        // ═════════════════════════════════════════════════════════
        //  POSITION — anchor + raw pixel offset, then on-screen clamp
        // ═════════════════════════════════════════════════════════
        const ImVec2 ds = io.DisplaySize;
        const int anchor = Menu::UI::wmAnchor & 3;

        const float W = PAD * 2.f + leadW + contentW;   // total pill width
        const float mx = Clampf(Menu::UI::wmPosX, 0.f, 4000.f);
        const float my = Clampf(Menu::UI::wmPosY, 0.f, 4000.f);

        float x = (anchor & 1) ? ds.x - W - mx : mx;
        float y = (anchor & 2) ? ds.y - H - my : my;

        const float maxX = ds.x - W - 2.f;
        const float maxY = ds.y - H - 2.f;
        x = Clampf(x, 2.f, maxX > 2.f ? maxX : 2.f);
        y = Clampf(y, 2.f, maxY > 2.f ? maxY : 2.f);

        // entrance: slide in from the anchored edge
        const float k = Menu::Anim::Ease::OutCubic(a);
        const float dirX = (anchor & 1) ? 1.f : -1.f;
        const float dirY = (anchor & 2) ? 1.f : -1.f;
        const ImVec2 p(x + (1.f - k) * 16.f * sc * dirX,
            y + (1.f - k) * 7.f * sc * dirY);
        const ImVec2 e(p.x + W, p.y + H);
        const float R = Clampf((float)s_rounding * sc, 2.f, H * 0.5f);

        // ═════════════════════════════════════════════════════════
        //  GLASS
        // ═════════════════════════════════════════════════════════
        const float pulse = 0.65f + 0.35f * Menu::Anim::Pulse(tNow, 1.6f);

        // outer accent glow
        if (s_glow) {
            for (int i = 4; i >= 1; --i) {
                float ex = (float)i * 1.7f * sc;
                float al = a * 0.020f * (float)(5 - i) * pulse;
                dl->AddRectFilled(ImVec2(p.x - ex, p.y - ex),
                    ImVec2(e.x + ex, e.y + ex),
                    MulAlpha(accent, al), R + ex);
            }
        }

        // soft drop shadow
        for (int i = 3; i >= 1; --i) {
            float ex = (float)i * 1.8f * sc;
            float oy = 1.4f * sc + (float)i * 0.8f * sc;
            int al = (int)(a * (30.f - (float)i * 6.f));
            dl->AddRectFilled(ImVec2(p.x - ex, p.y - ex + oy),
                ImVec2(e.x + ex, e.y + ex + oy),
                IM_COL32(0, 0, 0, al), R + ex);
        }

        // base glass
        dl->AddRectFilled(p, e, IM_COL32(17, 18, 23, (int)(242.f * a)), R);

        // top sheen / bottom shade
        dl->AddRectFilled(p, ImVec2(e.x, p.y + H * 0.52f),
            IM_COL32(255, 255, 255, (int)(7.f * a)),
            R, ImDrawFlags_RoundCornersTop);
        dl->AddRectFilled(ImVec2(p.x, e.y - H * 0.45f), e,
            IM_COL32(0, 0, 0, (int)(26.f * a)),
            R, ImDrawFlags_RoundCornersBottom);

        // accent wash from the left edge (inset by the corner radius so the
        // unrounded gradient can never poke outside the glass silhouette)
        if (s_gradient) {
            ImVec2 g0(p.x + R, p.y + 1.f);
            ImVec2 g1(e.x - R, e.y - 1.f);
            if (g1.x > g0.x && g1.y > g0.y)
                dl->AddRectFilledMultiColor(g0, g1,
                    MulAlpha(accent, a * 0.10f),
                    IM_COL32(0, 0, 0, 0),
                    IM_COL32(0, 0, 0, 0),
                    MulAlpha(accent, a * 0.045f));
        }

        // shimmer sweep
        if (s_shimmer) {
            float band = 54.f * sc;
            float t = Menu::Anim::Shimmer(tNow, 0.30f);
            float sx0 = p.x - band + t * (W + band * 2.f);
            ImU32 edge = IM_COL32(255, 255, 255, 0);
            ImU32 core = IM_COL32(255, 255, 255, (int)(a * 13.f));
            dl->AddRectFilledMultiColor(
                ImVec2(sx0, p.y + 2.5f * sc),
                ImVec2(sx0 + band, e.y - 2.5f * sc),
                edge, core, core, edge);
        }

        // borders
        dl->AddRect(p, e, MulAlpha(accent, a * 0.34f), R, 0, 1.f);
        dl->AddRect(ImVec2(p.x + 1.f, p.y + 1.f),
            ImVec2(e.x - 1.f, e.y - 1.f),
            IM_COL32(255, 255, 255, (int)(9.f * a)),
            R > 1.f ? R - 1.f : R, 0, 1.f);

        // accent spine on the left
        {
            float sx = p.x + 3.0f * sc;
            float sw = 2.0f * sc;
            float sy = p.y + 6.0f * sc;
            float sh = H - 12.0f * sc;
            dl->AddRectFilled(ImVec2(sx - 1.2f * sc, sy),
                ImVec2(sx + sw + 1.2f * sc, sy + sh),
                MulAlpha(accent, a * 0.14f * pulse), (sw + 2.4f * sc) * 0.5f);
            dl->AddRectFilled(ImVec2(sx, sy), ImVec2(sx + sw, sy + sh),
                MulAlpha(accentHot, a * 0.85f), sw * 0.5f);
        }

        // ═════════════════════════════════════════════════════════
        //  CONTENT
        // ═════════════════════════════════════════════════════════
        const float cy = p.y + H * 0.5f;
        float cx = p.x + PAD + 4.0f * sc;

        // avatar (or a live dot when the avatar is hidden)
        if (s_showAvatar) {
            const float ax = cx;
            const float ay = p.y + (H - AV) * 0.5f;
            const float ar = 6.0f * sc;
            ImTextureID tex = Menu::User::Avatar;

            if (tex) {
                dl->AddImageRounded(tex, ImVec2(ax, ay), ImVec2(ax + AV, ay + AV),
                    ImVec2(0, 0), ImVec2(1, 1),
                    IM_COL32(255, 255, 255, (int)(255.f * a)), ar);
            }
            else {
                dl->AddRectFilled(ImVec2(ax, ay), ImVec2(ax + AV, ay + AV),
                    MulAlpha(accent, a * 0.18f), ar);
                char ini[8];
                FirstGlyph(Menu::User::Name, ini);
                float ts = MeasureW(fName, FS_NAME, ini);
                dl->AddText(fName, FS_NAME,
                    ImVec2(ax + (AV - ts) * 0.5f, ay + (AV - FS_NAME) * 0.5f),
                    MulAlpha(accentHot, a), ini);
            }

            dl->AddRect(ImVec2(ax, ay), ImVec2(ax + AV, ay + AV),
                MulAlpha(accent, a * 0.55f), ar, 0, 1.f);

            // online dot
            float dx = ax + AV - 1.5f * sc;
            float dy = ay + AV - 1.5f * sc;
            dl->AddCircleFilled(ImVec2(dx, dy), 3.6f * sc,
                IM_COL32(14, 15, 19, (int)(255.f * a)), 12);
            dl->AddCircleFilled(ImVec2(dx, dy), 2.4f * sc,
                MulAlpha(U32(COLOR_SUCCESS), a), 12);

            cx = ax + AV + avatarGap;
        }
        else {
            dl->AddCircleFilled(ImVec2(cx + 2.f * sc, cy), 2.4f * sc,
                MulAlpha(U32(COLOR_SUCCESS), a * (0.6f + 0.4f * pulse)), 12);
            cx += 9.0f * sc;
        }

        for (int i = 0; i < n; ++i) {
            const Item& it = items[i];

            if (i > 0) {
                float lx = cx - SEP * 0.5f;
                dl->AddLine(ImVec2(lx, cy - 6.5f * sc),
                    ImVec2(lx, cy + 6.5f * sc),
                    IM_COL32(255, 255, 255, (int)(14.f * a)), 1.f);
                cx += SEP;
            }

            switch (it.kind) {
            case IT_TEXT:
                dl->AddText(fName, FS_NAME,
                    ImVec2(cx, cy - FS_NAME * 0.5f), it.textCol, it.text);
                cx += it.w;
                break;

            case IT_VAL: {
                float lw = MeasureW(fSmall, FS_LAB, it.label);
                dl->AddText(fSmall, FS_LAB,
                    ImVec2(cx, cy - FS_LAB * 0.5f), it.labelCol, it.label);

                float vx = cx + lw + 4.f * sc;
                dl->AddText(fBody, FS_VAL,
                    ImVec2(vx, cy - FS_VAL * 0.5f), it.textCol, it.text);

                if (it.spark > 0.f && s_fpsCount > 0) {
                    float sx0 = vx + MeasureW(fBody, FS_VAL, it.text) + 4.f * sc;
                    float top = cy - 5.f * sc;
                    float bot = cy + 5.f * sc;
                    float bw = SPARK_W / (float)kFpsBars;
                    const float maxFps = 240.f;

                    for (int b = 0; b < s_fpsCount; ++b) {
                        int idx = s_fpsCount - 1 - b;   // oldest on the left
                        float v = Clampf(s_fpsBars[idx], 0.f, maxFps);
                        float hgt = (v / maxFps) * (bot - top);
                        if (hgt < 1.f) hgt = 1.f;

                        float x0 = sx0 + (float)b * bw;
                        float ka = 0.20f + 0.45f *
                            ((float)(b + 1) / (float)kFpsBars);
                        dl->AddRectFilled(
                            ImVec2(x0 + 0.4f * sc, bot - hgt),
                            ImVec2(x0 + bw - 0.4f * sc, bot),
                            MulAlpha(accent, a * ka));
                    }
                }
                cx += it.w;
                break;
            }

            case IT_CHIP: {
                const float ch = 15.f * sc;
                const float cr = ch * 0.35f;
                ImVec2 c0(cx, cy - ch * 0.5f);
                ImVec2 c1(cx + it.w, cy + ch * 0.5f);

                dl->AddRectFilled(c0, c1, MulAlpha(accent, a * 0.14f), cr);
                dl->AddRect(c0, c1, MulAlpha(accent, a * 0.42f), cr, 0, 1.f);

                float tx = c0.x + 6.f * sc;
                if (it.icon) {
                    ImTextureID tex = Menu::Icons::Icon(it.icon);
                    if (tex) {
                        float isz = 8.5f * sc;
                        dl->AddImage(tex,
                            ImVec2(tx, cy - isz * 0.5f),
                            ImVec2(tx + isz, cy + isz * 0.5f),
                            ImVec2(0, 0), ImVec2(1, 1),
                            MulAlpha(accentHot, a));
                        tx += isz + 3.f * sc;
                    }
                }
                dl->AddText(fSmall, FS_CHIP,
                    ImVec2(tx, cy - FS_CHIP * 0.5f), it.textCol, it.text);
                cx += it.w;
                break;
            }

            case IT_KEY: {
                const float kh = 13.f * sc;
                const float kr = kh * 0.30f;
                ImVec2 c0(cx, cy - kh * 0.5f);
                ImVec2 c1(cx + it.w, cy + kh * 0.5f);

                dl->AddRectFilled(c0, c1,
                    IM_COL32(255, 255, 255, (int)(12.f * a)), kr);
                dl->AddRect(c0, c1,
                    IM_COL32(255, 255, 255, (int)(22.f * a)), kr, 0, 1.f);
                dl->AddText(fSmall, FS_CHIP,
                    ImVec2(c0.x + 5.f * sc, cy - FS_CHIP * 0.5f),
                    it.textCol, it.text);
                cx += it.w;
                break;
            }
            }
        }
    }

} // namespace Watermark
