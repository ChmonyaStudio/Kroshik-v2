// Cheat.cpp — v3 · FINAL (2026-10-11)
// C2712 fix: SEH-обёртки вынесены в отдельные функции без C++-объектов
#include "Cheat.h"
#include "Menu.h"
#include "Aimbot.h"
#include "Misc.h"
#include "Offsets.hpp"
#include "SpectatorList.h"
#include "AntiAim.h"
#include "Unload.h"
#include "NadeHelper.h"
#include "Trace.h"
#include "Chams.h"                 // ★ НОВОЕ
#include <chrono>
#include <cstdio>
#include <Windows.h>

extern void Log(const char* text);

static int   g_frameCount = 0;
static DWORD g_startTick = 0;

// =====================================================================
//  SEH-ОБЁРТКИ
// =====================================================================
static void Run_MiscWorld() {
    __try { Misc::RunWorld(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("!!! Misc::RunWorld CRASHED (outer)");
    }
}

static void Run_AntiAim() {
    __try { AntiAim::Run(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("!!! AntiAim::Run CRASHED");
    }
}

// ★ НОВОЕ: SEH-обёртка для Chams::Render()
static void Run_ChamsRender() {
    __try { Chams::Render(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! Chams::Render CRASHED"); logged = true; }
    }
}

static void Run_UpdateAntiOBS() {
    __try { Menu::UpdateAntiOBS(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("!!! Menu::UpdateAntiOBS CRASHED");
    }
}

static void Run_MiscInit() {
    __try { Misc::Init(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("!!! Misc::Init EXCEPTION"); }
}

static void Run_AimbotInit() {
    __try { Aimbot::Init(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("!!! Aimbot::Init EXCEPTION"); }
}

static void Run_SpectatorInit() {
    __try { SpectatorList::Init(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("!!! SpectatorList::Init EXCEPTION"); }
}

static void Run_AntiAimInit() {
    __try { AntiAim::Init(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("!!! AntiAim::Init EXCEPTION"); }
}

static void Run_NadeInit() {
    __try { NadeHelper::Init(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("!!! NadeHelper::Init EXCEPTION"); }
}

// ★ НОВОЕ: SEH-обёртка для Chams::Init()
static void Run_ChamsInit() {
    __try { Chams::Init(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("!!! Chams::Init EXCEPTION"); }
}

// ★ SEH-обёртка для Trace::Init
static bool Run_TraceInit() {
    __try {
        return Trace::Init();
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("!!! Trace::Init EXCEPTION");
        return false;
    }
}

// =====================================================================
//  INIT
// =====================================================================
void Cheat::Init()
{
    g_startTick = GetTickCount();
    g_frameCount = 0;

    Log("[Cheat] Init begin");

    // ★ Trace инициализируем позже — в Run(), когда engine2.dll точно загружен

    Run_MiscInit();      Log("[Cheat] Misc::Init done");
    Run_AimbotInit();    Log("[Cheat] Aimbot::Init done");
    Run_SpectatorInit(); Log("[Cheat] SpectatorList::Init done");
    //Run_AntiAimInit();   Log("[Cheat] AntiAim::Init done");
    Run_NadeInit();      Log("[Cheat] NadeHelper::Init done");
    //Run_ChamsInit();     Log("[Cheat] Chams::Init done");     // ★ НОВОЕ

    Log("[Cheat] Init done");
}

// =====================================================================
//  RUN — вызывается из MainThread (НЕ главный поток игры, НЕ Present)
// =====================================================================
void Cheat::Run()
{
    static auto lastToggleTime = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();

    g_frameCount++;

    // ★ Отложенный Trace::Init — через SEH-обёртку
    static bool s_traceInitTried = false;
    if (!s_traceInitTried) {
        if (GetModuleHandleA("engine2.dll")) {
            s_traceInitTried = true;
            if (Run_TraceInit()) Log("[Cheat] Trace::Init OK");
            else                 Log("[Cheat] Trace::Init FAILED");
        }
    }

    // ─── Toggle menu — edge-trigger
    static bool s_wasPressed = false;
    bool nowPressed = (GetAsyncKeyState(Menu::Settings::MenuKey) & 0x8000) != 0;
    if (nowPressed && !s_wasPressed &&
        std::chrono::duration_cast<std::chrono::milliseconds>(
            now - lastToggleTime).count() > 250)
    {
        Menu::Toggle();
        lastToggleTime = now;
        Log("[Cheat] Menu toggled");
    }
    s_wasPressed = nowPressed;

    // ─── Panic (edge-trigger)
    static bool s_panicWasPressed = false;
    bool panicNow = (GetAsyncKeyState(Menu::Settings::PanicKey) & 0x8000) != 0;
    if (panicNow && !s_panicWasPressed)
    {
        Log("[Cheat] PANIC KEY pressed");
        Menu::HvH::Enabled = false;
        Menu::Legit::Enabled = false;
        Menu::AntiAim::Enabled = false;
        Menu::ESP::Enabled = false;
        Menu::Misc::BunnyHop = false;
        Menu::Misc::AutoStrafe = false;
        Menu::World::Enabled = false;
        Menu::Misc::NadeHelper = false;
        Menu::Misc::ChatSpammer = false;
        if (Menu::IsOpen()) Menu::Toggle();
    }
    s_panicWasPressed = panicNow;

    // ─── UNLOAD (Выгрузка чита по END)
    static bool s_endWasPressed = false;
    bool endNow = (GetAsyncKeyState(VK_END) & 0x8000) != 0;
    if (endNow && !s_endWasPressed)
    {
        Log("[Cheat] END KEY pressed — Initiating full unload...");

        // Вызываем функцию выгрузки (она сама восстановит хуки и вызовет FreeLibrary)
        Unload::Unload();

        // Выходим из потока, чтобы код ниже не выполнялся на выгруженной DLL
        return;
    }
    s_endWasPressed = endNow;

    // ─── Heartbeat (раз в ~600 кадров)
    static int lastHeartbeatFrame = 0;
    if (g_frameCount - lastHeartbeatFrame >= 600) {
        lastHeartbeatFrame = g_frameCount;
        DWORD elapsed = GetTickCount() - g_startTick;
        float fps = (elapsed > 0) ? (g_frameCount * 1000.0f / elapsed) : 0.0f;
        char buf[256];
        snprintf(buf, sizeof(buf),
            "[Cheat] frame=%d fps~%.0f HvH=%d Legit=%d ESP=%d AA=%d Nade=%d",
            g_frameCount, fps,
            Menu::HvH::Enabled, Menu::Legit::Enabled, Menu::ESP::Enabled,
            Menu::AntiAim::Enabled, Menu::Misc::NadeHelper);
        Log(buf);
    }

    Run_MiscWorld();
    Run_AntiAim();
    Run_ChamsRender();   // ★ НОВОЕ
}