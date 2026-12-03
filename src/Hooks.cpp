// Hooks.cpp — v12 (safe, PanoramaUI without deep probe)
#include "Hooks.h"
#include "Menu.h"
#include "ESP.h"
#include "Splash.h"
#include "Misc.h"
#include "SpectatorList.h"
#include "AntiAim.h"
#include "Movement.h"
#include "CreateMoveHook.h"
#include "NadeHelper.h"
#include "Assets.h"
#include "MenuIcons.h"
#include "AutoPeek.h"
#include "Chams.h"
#include "MinHook.h"
#include "Aimbot.h"
#include "PanoramaUI.h"
#include "imgui/imgui.h"
#include "imgui/imgui_impl_dx11.h"
#include "imgui/imgui_impl_win32.h"

#include <atomic>
#include <cstdio>
#include <cstdarg>
#include <Windows.h>

extern void Log(const char* text);
extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static void L(const char* fmt, ...) {
    char buf[512];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Log(buf);
}

// =====================================================================
//  STATICS
// =====================================================================
ID3D11Device* Hooks::pDevice = nullptr;
ID3D11DeviceContext* Hooks::pContext = nullptr;
ID3D11RenderTargetView* Hooks::pRenderTargetView = nullptr;
HWND                     Hooks::hWindow = nullptr;

void** Hooks::pPresentVTable = nullptr;
void* Hooks::oPresentAddr = nullptr;

using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
using ResizeBuffersFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);

static PresentFn       oPresent = nullptr;
static ResizeBuffersFn oResizeBuffers = nullptr;
static WNDPROC         oWndProc = nullptr;

static std::atomic<bool> g_init{ false };
static std::atomic<bool> g_shuttingDown{ false };
static std::atomic<bool> g_hookInstalled{ false };
static std::atomic<bool> g_hookThreadStarted{ false };
static std::atomic<bool> g_needResize{ false };
static std::atomic<bool> g_mhReady{ false };

static int g_presentCount = 0;

bool Hooks::IsInitialized() { return g_init.load(); }
bool Hooks::IsShuttingDown() { return g_shuttingDown.load(); }

static LRESULT  __stdcall WndProc(HWND, UINT, WPARAM, LPARAM);
static HRESULT  __stdcall hkPresent(IDXGISwapChain*, UINT, UINT);
static HRESULT  __stdcall hkResizeBuffers(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
static DWORD    WINAPI    SimpleHookThread(LPVOID);
static DWORD    WINAPI    DeferredInitThread(LPVOID);

// =====================================================================
//  SEH wrappers
// =====================================================================
static void SafeMenuRender() {
    __try { Menu::Render(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! Menu::Render CRASHED !!!"); logged = true; }
    }
}
static void SafeESPRender() {
    __try { ESP::Render(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! ESP::Render CRASHED !!!"); logged = true; }
    }
}
static void SafeChamsRender() {
    __try { Chams::Render(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! Chams::Render CRASHED !!!"); logged = true; }
    }
}
static void SafeNadeRender() {
    __try { NadeHelper::Render(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! NadeHelper::Render CRASHED !!!"); logged = true; }
    }
}
static void SafeSpectatorRender() {
    __try { SpectatorList::Render(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! SpectatorList::Render CRASHED !!!"); logged = true; }
    }
}
static void SafeMiscPresent() {
    __try { Misc::RunPresent(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! Misc::RunPresent CRASHED !!!"); logged = true; }
    }
}
static void SafeBombHud() {
    __try { Misc::RenderBombHud(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! Misc::RenderBombHud CRASHED !!!"); logged = true; }
    }
}
static void SafeAutoPeekRender() {
    __try { AutoPeek::Render(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! AutoPeek::Render CRASHED !!!"); logged = true; }
    }
}
static void SafeAutoPeekTick() {
    __try { AutoPeek::Tick(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! AutoPeek::Tick CRASHED !!!"); logged = true; }
    }
}
static void SafeAutoPeekPostThink() {
    __try { AutoPeek::PostThink(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! AutoPeek::PostThink CRASHED !!!"); logged = true; }
    }
}
static void SafePanoramaRun() {
    __try { PanoramaUI::Run(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! PanoramaUI::Run CRASHED !!!"); logged = true; }
    }
}
static void SafeAntiAimPostTick() {
    __try { AntiAim::PostTick(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! AntiAim::PostTick CRASHED !!!"); logged = true; }
    }
}
static void SafeCreateMoveTick() {
    __try { CreateMoveHook::Tick(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! CreateMoveHook::Tick CRASHED !!!"); logged = true; }
    }
}
static void SafeAimbotTick() {
    __try { Aimbot::Tick(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged) { Log("!!! Aimbot::Tick CRASHED !!!"); logged = true; }
    }
}
static void SafeCreateMoveShutdown() {
    __try { CreateMoveHook::Shutdown(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("[Hooks] CreateMove shutdown EXCEPTION");
    }
}
static void SafeSplashShutdown() {
    __try { Splash::Shutdown(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("[Hooks] Splash shutdown EXCEPTION");
    }
}
static void SafePanoramaShutdown() {
    __try { PanoramaUI::Shutdown(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("[Hooks] PanoramaUI shutdown EXCEPTION");
    }
}
static void SafeKillEffects(float dt) {
    __try { Misc::UpdateKillEffects(dt); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}

// =====================================================================
//  RTV
// =====================================================================
static bool CreateRTV(IDXGISwapChain* pSwapChain)
{
    if (!Hooks::pDevice || !pSwapChain) return false;

    if (Hooks::pRenderTargetView) {
        Hooks::pRenderTargetView->Release();
        Hooks::pRenderTargetView = nullptr;
    }

    ID3D11Texture2D* pBackBuffer = nullptr;
    HRESULT hr = pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pBackBuffer);
    if (FAILED(hr) || !pBackBuffer) {
        Log("[Hooks] GetBuffer(0) FAILED");
        return false;
    }

    hr = Hooks::pDevice->CreateRenderTargetView(pBackBuffer, nullptr, &Hooks::pRenderTargetView);
    pBackBuffer->Release();

    if (FAILED(hr) || !Hooks::pRenderTargetView) {
        Hooks::pRenderTargetView = nullptr;
        Log("[Hooks] CreateRenderTargetView FAILED");
        return false;
    }
    return true;
}

// =====================================================================
//  INPUT
// =====================================================================
static std::atomic<bool> g_menuInputActive{ false };

void Hooks::SetMenuInputActive(bool active)
{
    bool prev = g_menuInputActive.exchange(active);
    if (prev == active) return;

    if (active) {
        ClipCursor(nullptr);
        while (ShowCursor(TRUE) < 0) {}
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
        io.MouseDrawCursor = false;
    }
    else {
        HWND gameHwnd = Hooks::hWindow;
        if (gameHwnd) {
            RECT r{};
            if (GetClientRect(gameHwnd, &r)) {
                POINT tl{ r.left, r.top }, br{ r.right, r.bottom };
                ClientToScreen(gameHwnd, &tl);
                ClientToScreen(gameHwnd, &br);
                RECT clip{ tl.x, tl.y, br.x, br.y };
                ClipCursor(&clip);
            }
        }
        while (ShowCursor(FALSE) >= 0) {}
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
    }
}

bool Hooks::IsMenuInputActive() { return g_menuInputActive.load(); }

// =====================================================================
//  WNDPROC
// =====================================================================
static LRESULT __stdcall WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (g_shuttingDown.load() || !oWndProc)
        return DefWindowProcA(hWnd, msg, wParam, lParam);

    if (msg == WM_SIZE) {
        g_needResize.store(true);
        return CallWindowProc(oWndProc, hWnd, msg, wParam, lParam);
    }

    switch (msg) {
    case WM_NCHITTEST:
    case WM_ACTIVATE:
    case WM_ACTIVATEAPP:
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_SYSCOMMAND:
    case WM_DEVICECHANGE:
    case WM_DESTROY:
    case WM_CLOSE:
        return CallWindowProc(oWndProc, hWnd, msg, wParam, lParam);
    }

    if (g_init.load() && Menu::IsOpen()) {
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
            return true;

        switch (msg) {
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
        case WM_XBUTTONDOWN: case WM_XBUTTONUP:
        case WM_MOUSEWHEEL:  case WM_MOUSEHWHEEL:
        case WM_KEYDOWN:     case WM_KEYUP:
        case WM_SYSKEYDOWN:  case WM_SYSKEYUP:
        case WM_CHAR:        case WM_SYSCHAR:
        case WM_INPUT:
            return true;
        }
    }
    else {
        if (g_menuInputActive.load())
            Hooks::SetMenuInputActive(false);
    }

    return CallWindowProc(oWndProc, hWnd, msg, wParam, lParam);
}

// =====================================================================
//  INIT IMGUI
// =====================================================================
static bool InitImGui(IDXGISwapChain* pSwapChain)
{
    if (ImGui::GetCurrentContext() != nullptr) {
        Log("InitImGui: destroying stale context");
        ImGui::DestroyContext();
    }

    if (FAILED(pSwapChain->GetDevice(__uuidof(ID3D11Device), (void**)&Hooks::pDevice))) {
        Log("InitImGui: GetDevice FAILED");
        return false;
    }
    Hooks::pDevice->GetImmediateContext(&Hooks::pContext);

    DXGI_SWAP_CHAIN_DESC sd{};
    pSwapChain->GetDesc(&sd);
    Hooks::hWindow = sd.OutputWindow;

    oWndProc = (WNDPROC)SetWindowLongPtrA(Hooks::hWindow, GWLP_WNDPROC, (LONG_PTR)WndProc);
    Log("InitImGui: WndProc hooked");

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;

    Menu::Icons::LoadFonts(io);
    ImGui_ImplWin32_Init(Hooks::hWindow);
    ImGui_ImplDX11_Init(Hooks::pDevice, Hooks::pContext);
    Menu::Icons::LoadIcons();

    if (!CreateRTV(pSwapChain))
        Log("InitImGui: CreateRTV FAILED");
    else
        Log("InitImGui: RTV created");

    return true;
}

// =====================================================================
//  RESIZE
// =====================================================================
static HRESULT __stdcall hkResizeBuffers(IDXGISwapChain* pSwapChain,
    UINT BufferCount, UINT Width, UINT Height,
    DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
    Log("[Hooks] hkResizeBuffers called");

    if (Hooks::pRenderTargetView) {
        Hooks::pRenderTargetView->Release();
        Hooks::pRenderTargetView = nullptr;
    }

    HRESULT hr = oResizeBuffers
        ? oResizeBuffers(pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags)
        : E_FAIL;

    if (SUCCEEDED(hr))
        CreateRTV(pSwapChain);

    return hr;
}

// =====================================================================
//  PRESENT
// =====================================================================
static HRESULT __stdcall hkPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags)
{
    if (g_shuttingDown.load() || !oPresent)
        return oPresent ? oPresent(pSwapChain, SyncInterval, Flags) : S_OK;

    // Install hooks on first call with REAL game swapchain
    if (!g_hookInstalled.load()) {
        if (!pSwapChain) {
            Log("hkPresent: null swapchain");
            return S_OK;
        }
        void** pVTable = *reinterpret_cast<void***>(pSwapChain);
        if (!pVTable) {
            Log("hkPresent: null vtable");
            return S_OK;
        }
        Hooks::pPresentVTable = pVTable;
        Hooks::oPresentAddr = pVTable[8];
        oPresent = (PresentFn)pVTable[8];
        oResizeBuffers = (ResizeBuffersFn)pVTable[13];

        DWORD oldProtect = 0;
        if (VirtualProtect(&pVTable[8], sizeof(void*) * 2, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            pVTable[8] = (void*)&hkPresent;
            pVTable[13] = (void*)&hkResizeBuffers;
            VirtualProtect(&pVTable[8], sizeof(void*) * 2, oldProtect, &oldProtect);
            g_hookInstalled.store(true);
            Log("hkPresent: VTable hooks installed on game swapchain");
        }
    }

    if (++g_presentCount % 600 == 0) {
        char buf[64];
        snprintf(buf, sizeof(buf), "[Present] frame %d", g_presentCount);
        Log(buf);
    }

    if (!g_init.load()) {
        Log("hkPresent: initializing ImGui...");
        if (InitImGui(pSwapChain)) {
            g_init.store(true);
            Log("hkPresent: ImGui initialized OK");
        }
        else {
            Log("hkPresent: InitImGui FAILED");
        }
    }

    if (g_init.load() && !g_shuttingDown.load()) {
        if (IsIconic(Hooks::hWindow)) {
            Sleep(10);
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        // menu input
        {
            static bool s_lastOpen = false;
            bool nowOpen = Menu::IsOpen();
            if (nowOpen != s_lastOpen) {
                Hooks::SetMenuInputActive(nowOpen);
                s_lastOpen = nowOpen;
            }
        }

        if (g_needResize.exchange(false) || !Hooks::pRenderTargetView)
            CreateRTV(pSwapChain);

        SafeCreateMoveTick();
        SafeAimbotTick();
        SafeAntiAimPostTick();
        SafeAutoPeekTick();
        SafeAutoPeekPostThink();
        SafePanoramaRun();

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        SafeMenuRender();
        SafeESPRender();
        SafeChamsRender();
        SafeNadeRender();
        SafeSpectatorRender();
        SafeBombHud();
        SafeAutoPeekRender();
        SafeMiscPresent();
        SafeKillEffects(ImGui::GetIO().DeltaTime);

        ImGui::Render();

        if (Hooks::pRenderTargetView && Hooks::pContext) {
            ImGuiIO& io = ImGui::GetIO();
            D3D11_VIEWPORT vp{};
            vp.Width = (io.DisplaySize.x > 0.f) ? io.DisplaySize.x : 1920.f;
            vp.Height = (io.DisplaySize.y > 0.f) ? io.DisplaySize.y : 1080.f;
            vp.MaxDepth = 1.f;
            Hooks::pContext->RSSetViewports(1, &vp);
            Hooks::pContext->OMSetRenderTargets(1, &Hooks::pRenderTargetView, nullptr);
        }

        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }

    return oPresent(pSwapChain, SyncInterval, Flags);
}

// =====================================================================
//  SIMPLE HOOK THREAD (finds game swapchain and hooks VTable early)
// =====================================================================
static DWORD WINAPI SimpleHookThread(LPVOID)
{
    __try {
        Log("SimpleHookThread: started");

        MH_STATUS mhSt = MH_Initialize();
        if (mhSt != MH_OK) {
            L("[MinHook] MH_Initialize failed (%d)", (int)mhSt);
            return 1;
        }
        g_mhReady.store(true);
        Log("[MinHook] initialized");

        // Wait for dxgi.dll and d3d11.dll
        HMODULE hDXGI = GetModuleHandleA("dxgi.dll");
        for (int tries = 0; !hDXGI && !g_shuttingDown.load() && tries < 200; ++tries) {
            Sleep(50);
            hDXGI = GetModuleHandleA("dxgi.dll");
        }
        if (!hDXGI) {
            Log("SimpleHookThread: dxgi.dll not found");
            return 1;
        }
        Log("SimpleHookThread: dxgi.dll found");

        HMODULE hD3D11 = GetModuleHandleA("d3d11.dll");
        if (!hD3D11) {
            Log("SimpleHookThread: d3d11.dll not found");
            return 1;
        }

        // Create temp D3D device to get swapchain VTable
        ID3D11Device* pTempDevice = nullptr;
        ID3D11DeviceContext* pTempContext = nullptr;
        IDXGISwapChain* pTempSwapChain = nullptr;

        DXGI_SWAP_CHAIN_DESC sd = {};
        sd.BufferCount = 1;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = GetForegroundWindow(); // temporary
        sd.SampleDesc.Count = 1;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        D3D_FEATURE_LEVEL featureLevel;
        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
            D3D11_SDK_VERSION, &sd, &pTempSwapChain, &pTempDevice, &featureLevel, &pTempContext
        );

        if (SUCCEEDED(hr) && pTempSwapChain) {
            void** pVTable = *reinterpret_cast<void***>(pTempSwapChain);
            if (pVTable) {
                Hooks::pPresentVTable = pVTable;
                Hooks::oPresentAddr = pVTable[8];
                oPresent = (PresentFn)pVTable[8];
                oResizeBuffers = (ResizeBuffersFn)pVTable[13];

                DWORD oldProtect = 0;
                if (VirtualProtect(&pVTable[8], sizeof(void*) * 2, PAGE_EXECUTE_READWRITE, &oldProtect)) {
                    pVTable[8] = (void*)&hkPresent;
                    pVTable[13] = (void*)&hkResizeBuffers;
                    VirtualProtect(&pVTable[8], sizeof(void*) * 2, oldProtect, &oldProtect);
                    g_hookInstalled.store(true);
                    Log("SimpleHookThread: VTable hooks installed via temp device");
                }
            }

            // Cleanup temp resources
            if (pTempSwapChain) pTempSwapChain->Release();
            if (pTempContext) pTempContext->Release();
            if (pTempDevice) pTempDevice->Release();
        } else {
            Log("SimpleHookThread: D3D11CreateDeviceAndSwapChain FAILED");
        }

        // Wait for game to be ready (swapchain will be replaced on first hkPresent call with real swapchain)
        for (int tries = 0; !g_shuttingDown.load() && tries < 500; ++tries) {
            Sleep(10);
        }

        Log("SimpleHookThread: done");
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("!!! SimpleHookThread CRASHED !!!");
    }
    return 0;
}

// =====================================================================
//  HOOK THREAD (REMOVED - was creating temp D3D device causing freeze)
// =====================================================================
// static DWORD WINAPI HookThread(LPVOID) { ... }  // REMOVED

// =====================================================================
//  DEFERRED INIT THREAD (heavy work off main thread)
// =====================================================================
static DWORD WINAPI DeferredInitThread(LPVOID)
{
    __try {
        Log("DeferredInitThread: started");

        // Wait for client.dll to be fully loaded before scanning vtables
        // With timeout to avoid hanging in ExLoader self-load test
        static const DWORD MAX_WAIT_MS = 30000;
        DWORD startWait = GetTickCount();

        while (!GetModuleHandleA("client.dll") && !g_shuttingDown.load()) {
            if (GetTickCount() - startWait > MAX_WAIT_MS) {
                Log("DeferredInitThread: timeout waiting for client.dll");
                return 1;
            }
            Sleep(100);
        }
        if (g_shuttingDown.load()) return 1;
        Log("DeferredInitThread: client.dll confirmed loaded");

        Sleep(500); // Let game stabilize after injection

        __try { Movement::Init();  Log("[Hooks] Movement initialized"); }
        __except (EXCEPTION_EXECUTE_HANDLER) { Log("[Hooks] Movement init EXCEPTION"); }

        __try { AutoPeek::Init();  Log("[Hooks] AutoPeek initialized"); }
        __except (EXCEPTION_EXECUTE_HANDLER) { Log("[Hooks] AutoPeek init EXCEPTION"); }

        __try { AntiAim::Init();   Log("[Hooks] AntiAim initialized"); }
        __except (EXCEPTION_EXECUTE_HANDLER) { Log("[Hooks] AntiAim init EXCEPTION"); }

        __try { Chams::Init();     Log("[Hooks] Chams initialized"); }
        __except (EXCEPTION_EXECUTE_HANDLER) { Log("[Hooks] Chams init EXCEPTION"); }

        // CreateMoveHook init is heavy (vtable scan) - do it deferred
        __try {
            if (CreateMoveHook::Init()) Log("[Hooks] CreateMove hooked (deferred)");
            else                        Log("[Hooks] CreateMove hook FAILED (deferred)");
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            Log("[Hooks] CreateMove hook EXCEPTION (deferred)");
        }

        Log("DeferredInitThread: done");
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("!!! DeferredInitThread CRASHED !!!");
    }
    return 0;
}

// =====================================================================
//  INIT
// =====================================================================
bool Hooks::Init()
{
    if (g_hookThreadStarted.exchange(true))
        return true;

    Log("Hooks::Init() called");

    // Start simple hook thread (waits for game swapchain)
    HANDLE h1 = CreateThread(nullptr, 0, SimpleHookThread, nullptr, 0, nullptr);
    if (h1) CloseHandle(h1);

    // Start deferred init thread (heavy work)
    HANDLE h2 = CreateThread(nullptr, 0, DeferredInitThread, nullptr, 0, nullptr);
    if (h2) CloseHandle(h2);

    return true;
}

// =====================================================================
//  SHUTDOWN
// =====================================================================
void Hooks::Shutdown()
{
    if (g_shuttingDown.exchange(true))
        return;

    Log("Hooks::Shutdown() called");

    SafeCreateMoveShutdown();
    SafeSplashShutdown();
    SafePanoramaShutdown();

    if (hWindow && oWndProc) {
        SetWindowLongPtrA(hWindow, GWLP_WNDPROC, (LONG_PTR)oWndProc);
        oWndProc = nullptr;
        Log("Hooks::Shutdown: WndProc restored");
    }

    if (pPresentVTable && oPresentAddr && g_hookInstalled.load()) {
        DWORD oldProtect = 0;
        if (VirtualProtect(&pPresentVTable[8], sizeof(void*) * 2, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            pPresentVTable[8] = oPresentAddr;
            if (oResizeBuffers)
                pPresentVTable[13] = (void*)oResizeBuffers;
            VirtualProtect(&pPresentVTable[8], sizeof(void*) * 2, oldProtect, &oldProtect);
            Log("Hooks::Shutdown: VTable restored");
        }
        pPresentVTable = nullptr;
        oPresentAddr = nullptr;
        oPresent = nullptr;
        oResizeBuffers = nullptr;
        g_hookInstalled.store(false);
    }

    Sleep(150);

    if (g_init.load()) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        if (pRenderTargetView) { pRenderTargetView->Release(); pRenderTargetView = nullptr; }
        if (pContext) { pContext->Release();          pContext = nullptr; }
        if (pDevice) { pDevice->Release();           pDevice = nullptr; }

        g_init.store(false);
        Log("Hooks::Shutdown: ImGui + D3D released");
    }

    if (g_mhReady.load()) {
        MH_Uninitialize();
        g_mhReady.store(false);
        Log("[MinHook] uninitialized");
    }

    Log("Hooks::Shutdown: done");
}