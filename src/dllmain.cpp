// dllmain.cpp
#include <Windows.h>
#include <cstdio>
#include <mutex>
#include "Hooks.h"
#include "Cheat.h"
#include "Menu.h"
#include "Unload.h"

// =====================================================================
//  LOG
// =====================================================================
static std::mutex g_logMutex;

void Log(const char* text)
{
    std::lock_guard<std::mutex> lock(g_logMutex);

    FILE* f = nullptr;
    if (fopen_s(&f, "C:\\Users\\itpro\\Desktop\\kroshik.log", "a") != 0 || !f)
        return;

    SYSTEMTIME st;
    GetLocalTime(&st);

    fprintf(f, "[%02d:%02d:%02d.%03d][T:%lu] %s\n",
        st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
        GetCurrentThreadId(), text);

    fflush(f);
    fclose(f);
}

// =====================================================================
//  SINGLE-INSTANCE MUTEX
// =====================================================================
static HANDLE g_hMutex = nullptr;

static bool AcquireSingleInstance()
{
    g_hMutex = CreateMutexA(nullptr, FALSE, "Global\\Kroshik_SingleInstance_9F4E2A");
    if (!g_hMutex) return false;

    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(g_hMutex);
        g_hMutex = nullptr;
        return false;
    }
    return true;
}

// =====================================================================
//  DEBUG CONSOLE
// =====================================================================
static bool g_ConsoleAllocated = false;

static void CreateDebugConsole()
{
    FILE* f;
    if (::AllocConsole()) {
        g_ConsoleAllocated = true;
        freopen_s(&f, "CONOUT$", "w", stdout);
        freopen_s(&f, "CONOUT$", "w", stderr);
        freopen_s(&f, "CONIN$", "r", stdin);
        SetConsoleTitleA("Kroshik v2 - Debug");

        HWND hwnd = GetConsoleWindow();
        if (hwnd) {
            ShowWindow(hwnd, SW_HIDE);
        }
    }
}

static void DestroyDebugConsole()
{
    if (!g_ConsoleAllocated) return;
    fclose(stdout);
    fclose(stderr);
    fclose(stdin);
    ::FreeConsole();
    g_ConsoleAllocated = false;
}

// =====================================================================
//  FORWARD DECLARATIONS
// =====================================================================
static void OnUnloadCleanup();

// =====================================================================
//  MAIN LOOP THREAD
// =====================================================================
static volatile LONG g_Running = 1;
HMODULE g_hSelfModule = nullptr;

static DWORD WINAPI MainThread(LPVOID /*lpReserved*/)
{
    __try {
        CreateDebugConsole();
        Log("=== MainThread START ===");

        // Self-load test detection: if not cs2.exe — exit immediately
        char exePath[MAX_PATH];
        GetModuleFileNameA(nullptr, exePath, MAX_PATH);
        char* exeName = strrchr(exePath, '\\');
        exeName = exeName ? exeName + 1 : exePath;
        if (_stricmp(exeName, "cs2.exe") != 0) {
            Log("Not cs2.exe (self-load test?), exiting cleanly");
            return 0;
        }

        // Wait for critical game modules to load (with timeout for ExLoader self-load test)
        static const DWORD MAX_WAIT_MS = 30000;
        DWORD startWait = GetTickCount();

        Log("Waiting for client.dll...");
        while (!GetModuleHandleA("client.dll") && InterlockedCompareExchange(&g_Running, 1, 1) == 1) {
            if (GetTickCount() - startWait > MAX_WAIT_MS) {
                Log("Timeout waiting for client.dll, exiting thread");
                return 0;
            }
            Sleep(100);
        }
        if (InterlockedCompareExchange(&g_Running, 1, 1) != 1) return 0;
        Log("client.dll loaded");

        startWait = GetTickCount();
        Log("Waiting for dxgi.dll...");
        while (!GetModuleHandleA("dxgi.dll") && InterlockedCompareExchange(&g_Running, 1, 1) == 1) {
            if (GetTickCount() - startWait > MAX_WAIT_MS) {
                Log("Timeout waiting for dxgi.dll, exiting thread");
                return 0;
            }
            Sleep(100);
        }
        if (InterlockedCompareExchange(&g_Running, 1, 1) != 1) return 0;
        Log("dxgi.dll loaded");

        // Single-instance check MOVED HERE (out of DllMain)
        if (!AcquireSingleInstance()) {
            Log("!!! Already injected — aborting !!!");
            return 1;
        }

        Unload::SetModule(g_hSelfModule);
        Unload::RegisterCleanup(&OnUnloadCleanup);

        Log("Init hooks...");
        __try { Hooks::Init(); Log("Hooks initialized"); }
        __except (EXCEPTION_EXECUTE_HANDLER) { Log("!!! Hooks::Init CRASHED !!!"); }

        Log("Init cheat...");
        __try { Cheat::Init(); Log("Cheat initialized"); }
        __except (EXCEPTION_EXECUTE_HANDLER) { Log("!!! Cheat::Init CRASHED !!!"); }

        Log("Entering main loop...");
        while (InterlockedCompareExchange(&g_Running, 1, 1) == 1) {
            __try {
                Cheat::Run();
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                Log("!!! Cheat::Run CRASHED !!!");
            }
            Sleep(10);
        }
        Log("=== MAIN LOOP EXITED ===");
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("!!! MainThread UNHANDLED EXCEPTION !!!");
    }
    return 0;
}

// =====================================================================
//  CLEANUP
// =====================================================================
static void OnUnloadCleanup()
{
    Log("=== UNLOAD: cleanup start ===");
    InterlockedExchange(&g_Running, 0);

    __try { Hooks::Shutdown(); Log("Hooks shutdown: OK"); }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("Hooks shutdown: EXCEPTION"); }

    Sleep(120);

    __try { DestroyDebugConsole(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}

    if (g_hMutex) { CloseHandle(g_hMutex); g_hMutex = nullptr; }

    Log("=== UNLOAD: cleanup done ===");
}

// =====================================================================
//  DLL MAIN — MINIMAL CODE ONLY
// =====================================================================
BOOL APIENTRY DllMain(HMODULE hModule, DWORD dwReason, LPVOID /*lpReserved*/)
{
    __try {
        if (dwReason == DLL_PROCESS_ATTACH)
        {
            DisableThreadLibraryCalls(hModule);
            g_hSelfModule = hModule;

            // ONLY thread creation — NO Log, NO mutex, NO Unload, NO Hooks::Init
            CreateThread(nullptr, 0, MainThread, hModule, 0, nullptr);
        }
        else if (dwReason == DLL_PROCESS_DETACH)
        {
            InterlockedExchange(&g_Running, 0);
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        // DllMain must not crash the process under any circumstances
    }
    return TRUE;
}