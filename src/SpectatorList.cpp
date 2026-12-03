// SpectatorList.cpp — v9.3 (compatible with current OffsetsEx.hpp)
#include "SpectatorList.h"
#include "Menu.h"
#include "Lang.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "imgui/imgui.h"

#include <Windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>

extern void Log(const char* text);
#define L(key) Lang::Get(key)
namespace off = cs2_dumper::offsets::client_dll;

namespace SpectatorList {

    struct Spectator {
        uintptr_t controller = 0;
        char      name[64] = {};
        int       mode = 0;
        const char* modeName = "";
        bool      isEnemy = false;
        bool      isHltv = false;
        bool      isWatchingMe = false;
    };

    static Spectator s_live[32];  static int s_liveCount = 0;
    static Spectator s_prev[32];  static int s_prevCount = 0;
    static int       s_watcherCount = 0;

    static uintptr_t s_cachedEntitySystem = 0;
    static uintptr_t s_cachedLocalPawn = 0;
    static uintptr_t s_cachedLocalObsPawn = 0;
    static uintptr_t s_cachedLocalCtrl = 0;
    static uint8_t   s_cachedLocalTeam = 0;
    static DWORD     s_cacheTime = 0;
    static DWORD     s_scanTime = 0;

    static uintptr_t ClientBase() {
        static uintptr_t cached = 0;
        if (!cached) cached = (uintptr_t)GetModuleHandleA("client.dll");
        return cached;
    }
    static inline bool IsHeapPtr(uintptr_t p) {
        if (p < 0x10000 || p > 0x00007FFFFFFFFFFFULL) return false;
        return (p & 0x3) == 0;
    }
    template <typename T>
    static T RawRead(uintptr_t addr, T def = T{}) {
        if (!addr) return def;
        __try { return *reinterpret_cast<T*>(addr); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return def; }
    }
    static uintptr_t GetEntityByIndex(uintptr_t es, int index) {
        if (!es || index < 0 || index > 0x7FFF) return 0;
        uintptr_t listAddr = es + OffsetsEx::EntityList::LIST_OFFSET;
        uintptr_t chunk = RawRead<uintptr_t>(listAddr + 8 * (index / OffsetsEx::EntityList::IDENT_PER_CHUNK), 0);
        if (!IsHeapPtr(chunk)) return 0;
        uintptr_t identity = chunk + OffsetsEx::EntityList::IDENTITY_SIZE * (index % OffsetsEx::EntityList::IDENT_PER_CHUNK);
        return RawRead<uintptr_t>(identity + OffsetsEx::EntityList::IDENTITY_ENTITY, 0);
    }
    static const char* ModeName(int m) {
        switch (m) {
        case 1: return "DeathCam"; case 2: return "Freezecam";
        case 3: return "In-Eye";   case 4: return "1st Person";
        case 5: return "3rd Person";case 6: return "Roaming";
        case 7: return "Demo Roam";case 8: return "Demo Fixed";
        case 9: return "HLTV";     case 10:return "Pinned";
        default: return "Spec";
        }
    }
    static bool GetPlayerName(uintptr_t controller, char* out, size_t outSize) {
        out[0] = 0;
        if (!controller) return false;
        uintptr_t strPtr = RawRead<uintptr_t>(controller + OffsetsEx::PlayerController::m_sSanitizedPlayerName, 0);
        if (IsHeapPtr(strPtr)) {
            __try {
                size_t i = 0;
                for (; i < outSize - 1; i++) { char c = *(char*)(strPtr + i); if (!c) break; out[i] = c; }
                out[i] = 0;
                if (i > 0) return true;
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        uintptr_t raw = controller + OffsetsEx::PlayerController::m_iszPlayerName;
        __try {
            size_t i = 0;
            for (; i < outSize - 1; i++) { char c = *(char*)(raw + i); if (!c) break; out[i] = c; }
            out[i] = 0;
            return i > 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    static bool IsBotName(const char* n) {
        return n && n[0] && (_strnicmp(n, "BOT", 3) == 0 || _strnicmp(n, "БОТ", 3) == 0);
    }

    static void UpdateCache() {
        DWORD now = GetTickCount();
        if (now - s_cacheTime < 200 && s_cachedEntitySystem) return;
        s_cacheTime = now;
        uintptr_t client = ClientBase(); if (!client) return;

        s_cachedEntitySystem = RawRead<uintptr_t>(client + off::dwEntityList, 0);
        s_cachedLocalPawn = RawRead<uintptr_t>(client + off::dwLocalPlayerPawn, 0);
        s_cachedLocalCtrl = RawRead<uintptr_t>(client + off::dwLocalPlayerController, 0);

        if (!IsHeapPtr(s_cachedLocalPawn)) s_cachedLocalPawn = 0;
        if (!IsHeapPtr(s_cachedLocalCtrl)) s_cachedLocalCtrl = 0;

        s_cachedLocalObsPawn = 0;
        if (s_cachedLocalCtrl) {
            uint32_t h = RawRead<uint32_t>(s_cachedLocalCtrl + OffsetsEx::PlayerController::m_hObserverPawn, 0) & 0x7FFF;
            s_cachedLocalObsPawn = GetEntityByIndex(s_cachedEntitySystem, h);
            if (!IsHeapPtr(s_cachedLocalObsPawn)) s_cachedLocalObsPawn = 0;
        }
        s_cachedLocalTeam = s_cachedLocalPawn ? RawRead<uint8_t>(s_cachedLocalPawn + OffsetsEx::BaseEntity::m_iTeamNum, 0) : 0;
    }

    static void ScanSpectators() {
        DWORD now = GetTickCount();
        if (now - s_scanTime < 100) return;
        s_scanTime = now;

        s_liveCount = 0; s_watcherCount = 0;
        if (!IsHeapPtr(s_cachedEntitySystem) || !IsHeapPtr(s_cachedLocalPawn)) return;

        uintptr_t listAddr = s_cachedEntitySystem + OffsetsEx::EntityList::LIST_OFFSET;
        for (int ci = 0; ci < OffsetsEx::EntityList::MAX_CHUNKS && s_liveCount < 32; ci++) {
            uintptr_t chunk = RawRead<uintptr_t>(listAddr + 8 * ci, 0);
            if (!IsHeapPtr(chunk)) continue;
            for (int j = 0; j < OffsetsEx::EntityList::IDENT_PER_CHUNK && s_liveCount < 32; j++) {
                uintptr_t identity = chunk + OffsetsEx::EntityList::IDENTITY_SIZE * j;
                uintptr_t controller = RawRead<uintptr_t>(identity + OffsetsEx::EntityList::IDENTITY_ENTITY, 0);
                if (!IsHeapPtr(controller) || controller == s_cachedLocalCtrl) continue;

                if (RawRead<int>(controller + OffsetsEx::PlayerController::m_iConnected, 0) != 2) continue;

                uint32_t hObsPawn = RawRead<uint32_t>(controller + OffsetsEx::PlayerController::m_hObserverPawn, 0) & 0x7FFF;
                uintptr_t obsPawn = GetEntityByIndex(s_cachedEntitySystem, hObsPawn);
                if (!IsHeapPtr(obsPawn)) continue;

                uintptr_t obsSvc = RawRead<uintptr_t>(obsPawn + OffsetsEx::BasePlayerPawn::m_pObserverServices, 0);
                if (!IsHeapPtr(obsSvc)) continue;

                uint8_t mode = RawRead<uint8_t>(obsSvc + OffsetsEx::ObserverServices::m_iObserverMode, 0);
                if (mode == 0 || mode > 10) continue;

                uint32_t hTarget = RawRead<uint32_t>(obsSvc + OffsetsEx::ObserverServices::m_hObserverTarget, 0) & 0x7FFF;
                uintptr_t target = hTarget ? GetEntityByIndex(s_cachedEntitySystem, hTarget) : 0;
                bool watchingMe = (target == s_cachedLocalPawn) ||
                    (target == s_cachedLocalObsPawn) ||
                    (target == s_cachedLocalCtrl);

                char nameBuf[64] = { 0 };
                if (!GetPlayerName(controller, nameBuf, sizeof(nameBuf)) || IsBotName(nameBuf)) continue;

                uint8_t team = 0;
                uint32_t hPawn = RawRead<uint32_t>(controller + OffsetsEx::PlayerController::m_hPlayerPawn, 0) & 0x7FFF;
                uintptr_t myPawn = GetEntityByIndex(s_cachedEntitySystem, hPawn);
                if (IsHeapPtr(myPawn)) team = RawRead<uint8_t>(myPawn + OffsetsEx::BaseEntity::m_iTeamNum, 0);

                auto& sp = s_live[s_liveCount++];
                sp.controller = controller;
                strncpy_s(sp.name, nameBuf, _TRUNCATE);
                sp.mode = mode; sp.modeName = ModeName(mode);
                sp.isEnemy = (team != 0 && team != s_cachedLocalTeam);
                sp.isHltv = (mode == 8 || mode == 9);
                sp.isWatchingMe = watchingMe;
                if (watchingMe) s_watcherCount++;
            }
        }

        for (int i = 0; i < s_liveCount; i++) {
            bool found = false;
            for (int k = 0; k < s_prevCount; k++) {
                if (strcmp(s_live[i].name, s_prev[k].name) == 0) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                std::string m = "[Spec] + ";
                m += s_live[i].name;
                m += " (";
                m += (s_live[i].modeName ? s_live[i].modeName : "Unknown"); // Проверка на nullptr
                m += ", enemy:";
                m += (s_live[i].isEnemy ? "1" : "0");
                if (s_live[i].isWatchingMe) {
                    m += ", WATCHING ME";
                }
                m += ")";
                Log(m.c_str());
            }
        }
        for (int i = 0; i < s_prevCount; i++) {
            bool found = false;
            for (int k = 0; k < s_liveCount; k++) {
                if (strcmp(s_prev[i].name, s_live[k].name) == 0) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                std::string m = "[Spec] - ";
                m += s_prev[i].name;
                Log(m.c_str());
            }
        }
        s_prevCount = s_liveCount;
        memcpy(s_prev, s_live, sizeof(Spectator) * s_liveCount);
    }

    void Init() { s_liveCount = s_prevCount = s_watcherCount = 0; memset(s_live, 0, sizeof(s_live)); memset(s_prev, 0, sizeof(s_prev)); }
    int  GetCount() { return s_liveCount; }
    int  GetWatcherCount() { return s_watcherCount; }
    bool IsAnyWatching() { return s_liveCount > 0; }
    bool IsWatchingMe() { return s_watcherCount > 0; }

    static void DrawRow(const Spectator& s, bool enemiesOnly, bool watchingOnly, bool showMode) {
        if (enemiesOnly && !s.isEnemy) return;
        if (watchingOnly && !s.isWatchingMe) return;
        ImVec4 col(0.6f, 0.6f, 0.65f, 1.f);
        if (s.mode == 3) col = ImVec4(1.00f, 0.30f, 0.30f, 1.f);
        else if (s.mode == 5) col = ImVec4(1.00f, 0.55f, 0.10f, 1.f);
        else if (s.mode == 6 || s.mode == 7) col = ImVec4(0.50f, 0.80f, 1.00f, 1.f);
        if (s.isHltv) col = ImVec4(0.85f, 0.45f, 1.00f, 1.f);
        if (s.isWatchingMe) col = ImVec4(1.f, 0.15f, 0.15f, 1.f);
        ImGui::PushStyleColor(ImGuiCol_Text, col);
        if (showMode) ImGui::Text("%s %s [%s]", s.isWatchingMe ? "*" : " ", s.name, s.modeName);
        else          ImGui::Text("%s %s", s.isWatchingMe ? "*" : " ", s.name);
        ImGui::PopStyleColor();
    }

    void Render() {
        if (!Menu::Misc::SpectatorList) return;
        UpdateCache();
        ScanSpectators();

        bool menuOpen = Menu::IsOpen();
        if (!menuOpen && s_liveCount == 0) return;

        ImGuiIO& io = ImGui::GetIO();
        ImVec2 pos(io.DisplaySize.x - 260.f, 60.f);
        if (Menu::Misc::SpecListPosX || Menu::Misc::SpecListPosY) {
            pos.x = (float)Menu::Misc::SpecListPosX;
            pos.y = (float)Menu::Misc::SpecListPosY;
        }
        ImGui::SetNextWindowPos(pos, ImGuiCond_FirstUseEver);
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings;
        if (!menuOpen) flags |= ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMove;

        ImVec4 accent(Menu::UI::accent[0], Menu::UI::accent[1], Menu::UI::accent[2], Menu::UI::accent[3]);
        ImVec4 surfBg(Menu::UI::cardBg[0], Menu::UI::cardBg[1], Menu::UI::cardBg[2], 0.90f);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, Menu::UI::cardRound);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 8.f));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, surfBg);
        ImGui::Begin("##spectator_list", nullptr, flags);
        {
            ImGui::PushStyleColor(ImGuiCol_Text, s_watcherCount ? ImVec4(1.f, 0.2f, 0.2f, 1.f) : accent);
            ImGui::Text("%s: %d", L("SPECTATORS"), s_liveCount);
            if (s_watcherCount) {
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(1.f, 0.2f, 0.2f, 1.f), "| WATCH ME: %d", s_watcherCount);
            }
            ImGui::PopStyleColor();
            ImGui::Separator();

            bool enemies = Menu::Misc::SpecListEnemiesOnly;
            bool watching = Menu::Misc::SpecListWatchingOnly;
            bool showMode = Menu::Misc::SpecListShowMode;

            for (int i = 0; i < s_liveCount; i++) if (s_live[i].isWatchingMe) DrawRow(s_live[i], enemies, watching, showMode);
            for (int i = 0; i < s_liveCount; i++) if (!s_live[i].isWatchingMe) DrawRow(s_live[i], enemies, watching, showMode);

            if (menuOpen) {
                ImVec2 p = ImGui::GetWindowPos();
                Menu::Misc::SpecListPosX = (int)p.x;
                Menu::Misc::SpecListPosY = (int)p.y;
            }
        }
        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
    }

} // namespace SpectatorList