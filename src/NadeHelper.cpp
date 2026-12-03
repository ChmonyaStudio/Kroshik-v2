// NadeHelper.cpp — FINAL v20 (правильная формула + отладка)
#define _CRT_SECURE_NO_WARNINGS
#define _CRT_NONSTDC_NO_DEPRECATE

#include "NadeHelper.h"
#include "Menu.h"
#include "Assets.h"
#include "SvgLoader.h"
#include "Hooks.h"
#include "IconsFontAwesome6.h"
#include "imgui/imgui.h"
#include "nlohmann/json.hpp"
#include <Windows.h>
#include <fstream>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <cstring>

extern void Log(const char* text);
using json = nlohmann::json;

namespace NadeHelper {

    static void L(const char* fmt, ...) {
        char buf[512]; va_list ap; va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
        Log(buf);
    }

    // =====================================================================
    //  OFFSETS
    // =====================================================================
    constexpr uintptr_t OFF_dwLocalPlayerPawn = 0x2560698;
    constexpr uintptr_t OFF_dwViewMatrix = 0x2566910;
    constexpr uintptr_t OFF_dwViewAngles = 0x25767E8;
    constexpr uintptr_t OFF_dwEntityList = 0x2715828;
    constexpr uintptr_t OFF_m_pGameSceneNode = 0x330;
    constexpr uintptr_t OFF_m_vecAbsOrigin = 0xC8;
    constexpr uintptr_t OFF_m_pWeaponServices = 0x12F0;
    constexpr uintptr_t OFF_m_hActiveWeapon = 0x60;
    constexpr uintptr_t OFF_m_AttributeManager = 0x1290;
    constexpr uintptr_t OFF_m_Item = 0x50;
    constexpr uintptr_t OFF_m_iItemDefIndex = 0x1BA;

    enum IconIndex { ICON_SMOKE = 0, ICON_FLASH, ICON_HE, ICON_MOLOTOV, ICON_INC, ICON_DECOY, ICON_COUNT };

    // =====================================================================
    //  STRUCTS
    // =====================================================================
    struct LineupEntry {
        std::string from, to, weapon, description;
        Vector3     position;
        float       pitch = 0.f, yaw = 0.f;
        bool        jump = false, duck = false;
    };

    struct Group {
        Vector3          position;
        std::vector<int> indices;
        std::string      dominantWeapon;
    };

    struct NadeStyle {
        const char* icon;
        const char* name;
        ImU32       color;
        int         iconIdx;
    };

    // =====================================================================
    //  STATE
    // =====================================================================
    static std::vector<LineupEntry> s_lineups;
    static std::vector<Group>       s_groups;
    static std::string              s_map = "de_mirage";
    static int                      s_activeGroup = -1;
    static bool                     s_loaded = false;
    static ImTextureID              s_nadeIcons[ICON_COUNT] = {};

    // =====================================================================
    //  ЧИСТЫЕ C-ФУНКЦИИ
    // =====================================================================
    static bool SafeReadBytes(uintptr_t addr, void* out, size_t n) {
        if (!addr || !out || !n) return false;
        __try { memcpy(out, (const void*)addr, n); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    template <typename T>
    static T Read(uintptr_t addr, T def = T{}) {
        T r = def;
        SafeReadBytes(addr, &r, sizeof(T));
        return r;
    }

    static uintptr_t GetClient() {
        static uintptr_t c = 0;
        if (!c) c = (uintptr_t)GetModuleHandleA("client.dll");
        return c;
    }

    static bool IsValidPtr(uintptr_t p) {
        return p >= 0x10000 && p <= 0x7FFFFFFFFFFFULL;
    }

    static bool GetLocalPos(Vector3& out) {
        uintptr_t c = GetClient(); if (!c) return false;
        uintptr_t p = Read<uintptr_t>(c + OFF_dwLocalPlayerPawn, 0);
        if (!IsValidPtr(p)) return false;
        uintptr_t n = Read<uintptr_t>(p + OFF_m_pGameSceneNode, 0);
        if (!IsValidPtr(n)) return false;
        out = Read<Vector3>(n + OFF_m_vecAbsOrigin, Vector3{});
        return !out.IsZero();
    }

    static bool GetLocalAngles(float& pitch, float& yaw) {
        uintptr_t c = GetClient(); if (!c) return false;
        uintptr_t va = c + OFF_dwViewAngles;
        pitch = Read<float>(va + 0, 0.f);
        yaw = Read<float>(va + 4, 0.f);
        return std::isfinite(pitch) && std::isfinite(yaw);
    }

    static bool GetViewMatrix(float out[16]) {
        uintptr_t c = GetClient(); if (!c) return false;
        return SafeReadBytes(c + OFF_dwViewMatrix, out, sizeof(float) * 16);
    }

    static bool WorldToScreen(const Vector3& w, const float vm[16],
        float& sx, float& sy, float sw, float sh) {
        float clip = vm[12] * w.x + vm[13] * w.y + vm[14] * w.z + vm[15];
        if (clip < 0.001f) return false;
        float inv = 1.f / clip;
        float nx = (vm[0] * w.x + vm[1] * w.y + vm[2] * w.z + vm[3]) * inv;
        float ny = (vm[4] * w.x + vm[5] * w.y + vm[6] * w.z + vm[7]) * inv;
        sx = sw * 0.5f + nx * sw * 0.5f;
        sy = sh * 0.5f - ny * sh * 0.5f;
        return std::isfinite(sx) && std::isfinite(sy);
    }

    static uint16_t GetHeldGrenade() {
        uintptr_t c = GetClient(); if (!c) return 0;
        uintptr_t p = Read<uintptr_t>(c + OFF_dwLocalPlayerPawn, 0);
        if (!IsValidPtr(p)) return 0;
        uintptr_t ws = Read<uintptr_t>(p + OFF_m_pWeaponServices, 0);
        if (!IsValidPtr(ws)) return 0;
        uint32_t h = Read<uint32_t>(ws + OFF_m_hActiveWeapon, 0);
        if (!h || h == 0xFFFFFFFF) return 0;
        uintptr_t es = Read<uintptr_t>(c + OFF_dwEntityList, 0);
        if (!IsValidPtr(es)) return 0;
        int idx = h & 0x7FFF;
        uintptr_t ch = Read<uintptr_t>(es + 0x10 + 8 * (idx >> 9), 0);
        if (!IsValidPtr(ch)) return 0;
        uintptr_t wp = Read<uintptr_t>(ch + 0x70 * (idx & 0x1FF), 0);
        if (!IsValidPtr(wp)) return 0;
        return Read<uint16_t>(wp + OFF_m_AttributeManager + OFF_m_Item + OFF_m_iItemDefIndex, 0);
    }

    static const char* DefIdxToWeapon(uint16_t i) {
        switch (i) {
        case 43: return "weapon_flashbang";
        case 44: return "weapon_hegrenade";
        case 45: return "weapon_smokegrenade";
        case 46: return "weapon_molotov";
        case 47: return "weapon_decoy";
        case 48: return "weapon_incgrenade";
        }
        return nullptr;
    }

    static NadeStyle GetStyle(const std::string& w) {
        if (w == "weapon_smokegrenade") return { ICON_LC_SMOG,   "Smoke",      IM_COL32(200,200,200,255), ICON_SMOKE };
        if (w == "weapon_flashbang")    return { ICON_LC_BOLT,   "Flash",      IM_COL32(255,240,100,255), ICON_FLASH };
        if (w == "weapon_hegrenade")    return { ICON_LC_BOMB,   "HE",         IM_COL32(240, 90, 90,255), ICON_HE };
        if (w == "weapon_molotov")      return { ICON_LC_FIRE,   "Molotov",    IM_COL32(255,140, 40,255), ICON_MOLOTOV };
        if (w == "weapon_incgrenade")   return { ICON_LC_FIRE,   "Incendiary", IM_COL32(255,100, 30,255), ICON_INC };
        if (w == "weapon_decoy")        return { ICON_LC_CIRCLE, "Decoy",      IM_COL32(220,120,220,255), ICON_DECOY };
        return { ICON_LC_CIRCLE, "?", IM_COL32(180,180,180,255), -1 };
    }

    static void LoadIcons() {
        const char* p[ICON_COUNT] = {
            "C:\\kroshikv2\\assets\\icons\\smokegrenade.svg",
            "C:\\kroshikv2\\assets\\icons\\flashbang.svg",
            "C:\\kroshikv2\\assets\\icons\\hegrenade.svg",
            "C:\\kroshikv2\\assets\\icons\\molotov.svg",
            "C:\\kroshikv2\\assets\\icons\\incgrenade.svg",
            "C:\\kroshikv2\\assets\\icons\\decoy.svg",
        };
        for (int i = 0; i < ICON_COUNT; i++)
            s_nadeIcons[i] = SvgLoader::LoadSvg(p[i], 128, 128);
    }

    // =====================================================================
    //  JSON
    // =====================================================================
    static bool LoadFromFile(const std::string& path, const std::string& map) {
        std::ifstream f(path);
        if (!f.is_open()) return false;

        json j;
        try { f >> j; }
        catch (...) { return false; }
        if (!j.contains(map) || !j[map].is_array()) return false;

        s_lineups.clear();
        s_lineups.reserve(512);

        for (auto& item : j[map]) {
            LineupEntry e;

            if (item.contains("name") && item["name"].is_array()) {
                const auto& n = item["name"];
                if (n.size() > 0 && n[0].is_string()) e.from = n[0].get<std::string>();
                if (n.size() > 1 && n[1].is_string()) e.to = n[1].get<std::string>();
            }

            if (item.contains("position") && item["position"].is_array()) {
                const auto& p = item["position"];
                if (p.size() >= 3) {
                    e.position.x = p[0].get<float>();
                    e.position.y = p[1].get<float>();
                    e.position.z = p[2].get<float>();
                }
            }

            if (item.contains("viewangles") && item["viewangles"].is_array()) {
                const auto& v = item["viewangles"];
                if (v.size() >= 2) {
                    e.pitch = v[0].get<float>();
                    e.yaw = v[1].get<float>();
                }
            }

            if (item.contains("weapon") && item["weapon"].is_string())
                e.weapon = item["weapon"].get<std::string>();

            if (item.contains("grenade") && item["grenade"].is_object()) {
                const auto& g = item["grenade"];
                if (g.contains("jump") && g["jump"].is_boolean())
                    e.jump = g["jump"].get<bool>();
            }
            if (item.contains("duck") && item["duck"].is_boolean())
                e.duck = item["duck"].get<bool>();
            if (item.contains("description") && item["description"].is_string())
                e.description = item["description"].get<std::string>();

            s_lineups.push_back(e);
        }

        // Группировка
        s_groups.clear();
        const float TOL2 = 5.f * 5.f;
        auto norm = [](const std::string& w) {
            if (w == "weapon_molotov" || w == "weapon_incgrenade")
                return std::string("weapon_molotov");
            return w;
            };

        for (int i = 0; i < (int)s_lineups.size(); i++) {
            auto& l = s_lineups[i];
            std::string t = norm(l.weapon);
            int found = -1;
            for (int g = 0; g < (int)s_groups.size(); g++) {
                auto& grp = s_groups[g];
                float dx = grp.position.x - l.position.x;
                float dy = grp.position.y - l.position.y;
                float dz = grp.position.z - l.position.z;
                if (dx * dx + dy * dy + dz * dz >= TOL2) continue;
                if (norm(grp.dominantWeapon) != t) continue;
                found = g;
                break;
            }
            if (found < 0) {
                Group grp;
                grp.position = l.position;
                grp.dominantWeapon = l.weapon;
                grp.indices.push_back(i);
                s_groups.push_back(grp);
            }
            else {
                s_groups[found].indices.push_back(i);
            }
        }

        L("[Nade] Loaded %d lineups in %d groups",
            (int)s_lineups.size(), (int)s_groups.size());
        return true;
    }

    // =====================================================================
    //  3D MARKER (позиция)
    // =====================================================================
    static void DrawMarker(ImDrawList* dl, float sx, float sy,
        const NadeStyle& st, int count, float progress,
        bool active, bool isClose, bool withCounter)
    {
        float r = 16.f;
        if (isClose) r = 22.f;
        if (active)  r = 28.f;

        ImVec2 c(sx, sy), sh(sx + 1.f, sy + 1.f);
        ImU32 fill = (st.color & 0x00FFFFFF) | 0x44000000;
        ImU32 ring = st.color;
        ImU32 pulse = (st.color & 0x00FFFFFF) | 0x66000000;
        if (!active && !isClose)
            ring = (st.color & 0x00FFFFFF) | 0x99000000;

        dl->AddCircleFilled(sh, r + 2.f, IM_COL32(0, 0, 0, 150), 32);
        dl->AddCircleFilled(c, r, fill, 32);
        dl->AddCircle(c, r, ring, 32, active ? 3.f : 2.f);

        if (active) {
            float t = (float)(GetTickCount64() % 1000000) * 0.004f;
            dl->AddCircle(c, r * (1.f + 0.15f * sinf(t)) + 5.f, pulse, 32, 2.f);
        }

        if (progress > 0.01f) {
            float fr = r + 8.f;
            float a0 = -3.14159265f * 0.5f;
            float a1 = a0 + 3.14159265f * 2.f * progress;
            dl->PathArcTo(c, fr, -3.14159265f * 0.5f, 3.14159265f * 1.5f, 64);
            dl->PathStroke(IM_COL32(0, 0, 0, 120), 0, 3.5f);
            ImU32 pc = (progress > 0.95f) ? IM_COL32(80, 255, 120, 255) : st.color;
            dl->PathArcTo(c, fr, a0, a1, 64);
            dl->PathStroke(pc, 0, 3.f);
        }

        bool iconDrawn = false;
        if (st.iconIdx >= 0 && st.iconIdx < ICON_COUNT && s_nadeIcons[st.iconIdx]) {
            float sz = r * 1.30f;
            dl->AddImage(s_nadeIcons[st.iconIdx],
                ImVec2(sx - sz * 0.5f, sy - sz * 0.5f),
                ImVec2(sx + sz * 0.5f, sy + sz * 0.5f));
            iconDrawn = true;
        }
        if (!iconDrawn) {
            ImFont* f = ImGui::GetFont();
            if (f) {
                ImVec2 isz = f->CalcTextSizeA(r, FLT_MAX, 0.f, st.icon);
                dl->AddText(f, r, ImVec2(sx - isz.x * 0.5f, sy - isz.y * 0.5f),
                    st.color, st.icon);
            }
        }

        if (!withCounter || count <= 1) return;

        ImFont* f = ImGui::GetFont();
        if (!f) return;

        char cnt[16];
        snprintf(cnt, sizeof(cnt), "x%d", count);
        float fs = ImGui::GetFontSize() * 0.60f;
        ImVec2 sz = f->CalcTextSizeA(fs, FLT_MAX, 0.f, cnt);

        float cx = sx + r * 0.55f;
        float cy = sy - r * 0.55f;
        float pr = 7.f;

        dl->AddCircleFilled(ImVec2(cx, cy), pr, IM_COL32(20, 20, 26, 235), 16);
        dl->AddCircle(ImVec2(cx, cy), pr, (st.color & 0x00FFFFFF) | 0xCC000000, 16, 1.2f);
        dl->AddText(f, fs, ImVec2(cx - sz.x * 0.5f, cy - sz.y * 0.5f), st.color, cnt);
    }

    // =====================================================================
    //  ★ ЭКРАННЫЙ AIM-МАРКЕР (куда навести мышь)
    //  Логика: разница углов × пиксели-на-градус
    // =====================================================================
    static void DrawScreenAim(ImDrawList* dl, float sw, float sh,
        float curPitch, float curYaw,
        const LineupEntry& e, const NadeStyle& st)
    {
        // Разница углов
        float dYaw = e.yaw - curYaw;
        float dPitch = e.pitch - curPitch;

        while (dYaw > 180.f) dYaw -= 360.f;
        while (dYaw < -180.f) dYaw += 360.f;

        // FOV игры
        float fov = Menu::Misc::NadeHelperFov;
        if (fov < 30.f) fov = 90.f;

        // Пиксели на градус — для CS2 одинаково по обеим осям
        float pxPerDeg = sw / fov;

        // ★ ПРАВИЛЬНАЯ формула — БЕЗ минуса
        float targetX = sw * 0.5f + dYaw * pxPerDeg;
        float targetY = sh * 0.5f + dPitch * pxPerDeg;

        // Точность
        float angDist = sqrtf(dYaw * dYaw + dPitch * dPitch);
        float accuracy = 1.f - angDist / 15.f;
        if (accuracy < 0.f) accuracy = 0.f;
        if (accuracy > 1.f) accuracy = 1.f;

        ImU32 col = st.color;
        if (accuracy > 0.85f) col = IM_COL32(80, 255, 120, 255);

        ImVec2 c(targetX, targetY);

        // Внешний круг
        dl->AddCircle(c, 20.f, IM_COL32(0, 0, 0, 200), 32, 3.f);
        dl->AddCircle(c, 20.f, col, 32, 2.f);

        // Центр
        dl->AddCircleFilled(c, 5.f, col, 16);
        dl->AddCircleFilled(c, 2.5f, IM_COL32(255, 255, 255, 255), 12);

        // Крестик
        dl->AddLine(ImVec2(targetX - 30, targetY), ImVec2(targetX - 16, targetY), col, 2.f);
        dl->AddLine(ImVec2(targetX + 16, targetY), ImVec2(targetX + 30, targetY), col, 2.f);
        dl->AddLine(ImVec2(targetX, targetY - 30), ImVec2(targetX, targetY - 16), col, 2.f);
        dl->AddLine(ImVec2(targetX, targetY + 16), ImVec2(targetX, targetY + 30), col, 2.f);

        // Дуга заполнения
        if (accuracy > 0.01f) {
            float a0 = -3.14159265f * 0.5f;
            float a1 = a0 + 3.14159265f * 2.f * accuracy;
            dl->PathArcTo(c, 26.f, a0, a1, 48);
            dl->PathStroke(col, 0, 3.f);
        }

        // Инфо-бокс СНИЗУ
        char l1[128];
        if (!e.from.empty() && !e.to.empty())
            snprintf(l1, sizeof(l1), "%s -> %s", e.from.c_str(), e.to.c_str());
        else if (!e.to.empty())
            snprintf(l1, sizeof(l1), "-> %s", e.to.c_str());
        else
            snprintf(l1, sizeof(l1), "lineup");

        char l2[160];
        snprintf(l2, sizeof(l2), "%s", st.name);
        if (e.jump && e.duck) strncat(l2, " | JUMP + DUCK", sizeof(l2) - strlen(l2) - 1);
        else if (e.jump)      strncat(l2, " | JUMP", sizeof(l2) - strlen(l2) - 1);
        else if (e.duck)      strncat(l2, " | DUCK", sizeof(l2) - strlen(l2) - 1);
        else                  strncat(l2, " | STAND", sizeof(l2) - strlen(l2) - 1);

        char l3[128];
        snprintf(l3, sizeof(l3), "pitch %.1f   yaw %.1f", e.pitch, e.yaw);

        char l4[160];
        if (!e.description.empty())
            snprintf(l4, sizeof(l4), ">> %s", e.description.c_str());
        else
            snprintf(l4, sizeof(l4), ">> %.0f%% наведено", accuracy * 100.f);

        ImFont* f = ImGui::GetFont();
        if (!f) return;

        float fs = ImGui::GetFontSize() * 0.85f;
        ImVec2 s1 = f->CalcTextSizeA(fs, FLT_MAX, 0.f, l1);
        ImVec2 s2 = f->CalcTextSizeA(fs, FLT_MAX, 0.f, l2);
        ImVec2 s3 = f->CalcTextSizeA(fs, FLT_MAX, 0.f, l3);
        ImVec2 s4 = f->CalcTextSizeA(fs, FLT_MAX, 0.f, l4);

        float maxW = s1.x;
        if (s2.x > maxW) maxW = s2.x;
        if (s3.x > maxW) maxW = s3.x;
        if (s4.x > maxW) maxW = s4.x;

        float padX = 8.f, padY = 5.f;
        float bw = maxW + padX * 2.f;
        float bh = s1.y + s2.y + s3.y + s4.y + padY * 2.f + 9.f;

        float bx = targetX - bw * 0.5f;
        float by = targetY + 40.f;

        dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + bh),
            IM_COL32(15, 15, 22, 240), 6.f);
        dl->AddRect(ImVec2(bx, by), ImVec2(bx + bw, by + bh),
            (st.color & 0x00FFFFFF) | 0xAA000000, 6.f, 0, 1.5f);
        dl->AddRectFilled(ImVec2(bx, by + 4.f),
            ImVec2(bx + 3.f, by + bh - 4.f), st.color, 2.f);

        float tx = bx + padX, ty = by + padY;

        dl->AddText(f, fs, ImVec2(tx, ty), st.color, l1); ty += s1.y + 1.f;
        dl->AddText(f, fs, ImVec2(tx, ty), IM_COL32(230, 230, 235, 255), l2); ty += s2.y + 1.f;
        dl->AddText(f, fs, ImVec2(tx, ty), IM_COL32(255, 220, 100, 255), l3); ty += s3.y + 1.f;
        dl->AddText(f, fs, ImVec2(tx, ty), IM_COL32(160, 200, 255, 255), l4);
    }

    // =====================================================================
    //  RENDER
    // =====================================================================
    void Render() {
        static bool iconsLoaded = false;
        if (!iconsLoaded && Hooks::pDevice != nullptr) {
            iconsLoaded = true;
            LoadIcons();
        }

        if (!Menu::Misc::NadeHelper) return;
        if (!Menu::Misc::NadeHelperActive) return;
        if (!s_loaded || s_groups.empty()) return;

        float vm[16];
        if (!GetViewMatrix(vm)) return;

        ImGuiIO& io = ImGui::GetIO();
        float sw = io.DisplaySize.x, sh = io.DisplaySize.y;
        if (sw < 100.f || sh < 100.f) return;

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        if (!dl) return;

        Vector3 localPos{};
        bool haveLocal = GetLocalPos(localPos);

        float curPitch = 0.f, curYaw = 0.f;
        GetLocalAngles(curPitch, curYaw);

        uint16_t heldIdx = GetHeldGrenade();
        const char* heldWeapon = DefIdxToWeapon(heldIdx);

        float radiusM = Menu::Misc::NadeMarkerRadius;
        if (radiusM < 1.f) radiusM = 12.f;
        float radiusU = radiusM * 39.37f;
        float maxDistSq = radiusU * radiusU;

        const float activeDistSq = (5.f * 39.37f) * (5.f * 39.37f);
        const float closeDistSq = (8.f * 39.37f) * (8.f * 39.37f);

        s_activeGroup = -1;

        for (int g = 0; g < (int)s_groups.size(); g++) {
            Group& grp = s_groups[g];

            float distSq = 0.f;
            if (haveLocal) {
                float dx = grp.position.x - localPos.x;
                float dy = grp.position.y - localPos.y;
                distSq = dx * dx + dy * dy;
                if (distSq > maxDistSq) continue;
            }

            float sx, sy;
            if (!WorldToScreen(grp.position, vm, sx, sy, sw, sh)) continue;
            if (sx < -100.f || sx > sw + 100.f) continue;
            if (sy < -100.f || sy > sh + 100.f) continue;

            // Фильтр по гранате
            if (Menu::Misc::NadeOnlyForHeld) {
                if (!heldWeapon) continue;
                bool match = (grp.dominantWeapon == heldWeapon);
                if (!match) {
                    bool gF = (grp.dominantWeapon == "weapon_molotov" ||
                        grp.dominantWeapon == "weapon_incgrenade");
                    bool hF = (std::string(heldWeapon) == "weapon_molotov" ||
                        std::string(heldWeapon) == "weapon_incgrenade");
                    match = (gF && hF);
                }
                if (!match) continue;
            }

            NadeStyle st = GetStyle(grp.dominantWeapon);
            bool isClose = (distSq < closeDistSq);
            bool active = (distSq < activeDistSq);

            float progress = 0.f;
            if (distSq > 0.f && maxDistSq > 0.f) {
                float d = sqrtf(distSq);
                progress = 1.f - d / radiusU;
                if (progress < 0.f) progress = 0.f;
                if (progress > 1.f) progress = 1.f;
            }
            else progress = 1.f;

            if (active && s_activeGroup < 0)
                s_activeGroup = g;

            // 3D маркер на позиции
            DrawMarker(dl, sx, sy, st, (int)grp.indices.size(), progress,
                active, isClose, true);

            if (!active) continue;

            // ★ Экранный aim-маркер
            for (int idx : grp.indices) {
                const LineupEntry& e = s_lineups[idx];

                if (Menu::Misc::NadeOnlyForHeld && heldWeapon) {
                    bool match = (e.weapon == heldWeapon);
                    if (!match) {
                        bool eF = (e.weapon == "weapon_molotov" ||
                            e.weapon == "weapon_incgrenade");
                        bool hF = (std::string(heldWeapon) == "weapon_molotov" ||
                            std::string(heldWeapon) == "weapon_incgrenade");
                        match = (eF && hF);
                    }
                    if (!match) continue;
                }

                DrawScreenAim(dl, sw, sh, curPitch, curYaw, e, st);
                break;
            }
        }
    }

    // =====================================================================
    //  PUBLIC
    // =====================================================================
    void Init() {
        L("[Nade] Init");
        std::string path = Assets::Data::Grenades();
        if (LoadFromFile(path, s_map)) {
            s_loaded = true;
            L("[Nade] LOADED OK");
        }
    }

    void Run() {}

    void Shutdown() {
        s_lineups.clear();
        s_groups.clear();
        s_loaded = false;

        for (int i = 0; i < ICON_COUNT; i++) {
            if (s_nadeIcons[i]) {
                ((ID3D11ShaderResourceView*)s_nadeIcons[i])->Release();
                s_nadeIcons[i] = 0;
            }
        }
    }

    const char* GetCurrentMapName() { return s_map.c_str(); }
    int         GetLineupCount() { return (int)s_lineups.size(); }
    int         GetActiveLineupIndex() { return s_activeGroup; }

    void RenderMenu() {
        if (!Menu::Misc::NadeHelper) return;
        ImGui::TextColored(ImVec4(1.f, 0.5f, 0.f, 1.f), "Nade Helper");
        ImGui::Separator();
        ImGui::Text("Lineups: %d in %d groups", (int)s_lineups.size(), (int)s_groups.size());

        ImGui::SliderFloat("Marker radius (m)", &Menu::Misc::NadeMarkerRadius, 3.f, 30.f, "%.0f m");
        ImGui::SliderFloat("Game FOV", &Menu::Misc::NadeHelperFov, 60.f, 120.f, "%.0f");
        ImGui::Checkbox("Only for held grenade", &Menu::Misc::NadeOnlyForHeld);

        if (s_activeGroup >= 0 && s_activeGroup < (int)s_groups.size())
            ImGui::TextColored(ImVec4(1.f, 0.8f, 0.2f, 1.f), "On group");
        else
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.f), "Not on any group");
    }

} // namespace NadeHelper