// Hooks.h
#pragma once
#include "MinHook.h"
#include <d3d11.h>
#include <dxgi.h>
#include <atomic>

namespace Hooks
{
    bool Init();
    void Shutdown();

    extern ID3D11Device* pDevice;
    extern ID3D11DeviceContext* pContext;
    extern HWND                    hWindow;
    extern ID3D11RenderTargetView* pRenderTargetView;
    extern ID3D11Device* g_pd3dDevice;
    extern void** pPresentVTable;
    extern void* oPresentAddr;

    bool IsInitialized();
    bool IsShuttingDown();
    // ★ Input control — снять/вернуть курсор
    void SetMenuInputActive(bool active);
    bool IsMenuInputActive();
}