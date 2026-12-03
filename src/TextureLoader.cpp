// TextureLoader.cpp — SAFE версия
#include "TextureLoader.h"
#include "Hooks.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"

#include <cstdio>
#include <Windows.h>
#include <shellapi.h>

extern void Log(const char* text);

namespace {

    void TL_Log(const char* fmt, ...) {
        char buf[512];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        Log(buf);
    }

    // ★ Load .ico using Windows API
    bool LoadIcoFromFile(const char* filename,
        ID3D11ShaderResourceView** out_srv,
        int* out_width,
        int* out_height)
    {
        if (out_srv) *out_srv = nullptr;
        if (out_width) *out_width = 0;
        if (out_height) *out_height = 0;

        if (!filename || !filename[0]) return false;
        if (Hooks::pDevice == nullptr) return false;

        HICON hIcon = (HICON)LoadImageA(nullptr, filename, IMAGE_ICON, 0, 0,
            LR_LOADFROMFILE | LR_DEFAULTSIZE | LR_SHARED);
        if (!hIcon) {
            TL_Log("[Tex] LoadImage FAIL (ico): %s", filename);
            return false;
        }

        ICONINFO ii = {};
        if (!GetIconInfo(hIcon, &ii)) {
            DestroyIcon(hIcon);
            TL_Log("[Tex] GetIconInfo FAIL: %s", filename);
            return false;
        }

        BITMAP bmp = {};
        GetObjectA(ii.hbmColor ? ii.hbmColor : ii.hbmMask, sizeof(BITMAP), &bmp);
        int width = bmp.bmWidth;
        int height = bmp.bmHeight;

        HDC hdcScreen = GetDC(nullptr);
        HDC hdcMem = CreateCompatibleDC(hdcScreen);
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = width;
        bmi.bmiHeader.biHeight = -height; // top-down
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        void* bits = nullptr;
        HBITMAP hDib = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hDib);

        DrawIconEx(hdcMem, 0, 0, hIcon, width, height, 0, nullptr, DI_NORMAL);

        SelectObject(hdcMem, hOld);
        DeleteDC(hdcMem);
        ReleaseDC(nullptr, hdcScreen);
        if (ii.hbmColor) DeleteObject(ii.hbmColor);
        if (ii.hbmMask) DeleteObject(ii.hbmMask);
        DestroyIcon(hIcon);

        if (!bits) {
            TL_Log("[Tex] CreateDIBSection FAIL: %s", filename);
            return false;
        }

        D3D11_TEXTURE2D_DESC desc = {};
        desc.Width = (UINT)width;
        desc.Height = (UINT)height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.SampleDesc.Quality = 0;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        desc.CPUAccessFlags = 0;
        desc.MiscFlags = 0;

        D3D11_SUBRESOURCE_DATA subData = {};
        subData.pSysMem = bits;
        subData.SysMemPitch = (UINT)(width * 4);
        subData.SysMemSlicePitch = 0;

        ID3D11Texture2D* pTexture = nullptr;
        __try {
            HRESULT hr = Hooks::pDevice->CreateTexture2D(&desc, &subData, &pTexture);
            if (FAILED(hr) || !pTexture) {
                DeleteObject(hDib);
                TL_Log("[Tex] CreateTexture2D FAIL (ico): %s", filename);
                return false;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            DeleteObject(hDib);
            TL_Log("[Tex] CreateTexture2D EXCEPTION (ico): %s", filename);
            return false;
        }

        ID3D11ShaderResourceView* srv = nullptr;
        __try {
            HRESULT hr = Hooks::pDevice->CreateShaderResourceView(pTexture, nullptr, &srv);
            if (FAILED(hr) || !srv) {
                pTexture->Release();
                DeleteObject(hDib);
                TL_Log("[Tex] CreateSRV FAIL (ico): %s", filename);
                return false;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            pTexture->Release();
            DeleteObject(hDib);
            TL_Log("[Tex] CreateSRV EXCEPTION (ico): %s", filename);
            return false;
        }

        pTexture->Release();
        DeleteObject(hDib);

        if (out_srv)    *out_srv = srv;
        if (out_width)  *out_width = width;
        if (out_height) *out_height = height;

        TL_Log("[Tex] OK (ico) %s (%dx%d)", filename, width, height);
        return true;
    }

    // ★ Чистая C-функция — без C++ объектов — можно __try
    bool SafeCreateTexture(
        ID3D11Device* device,
        const D3D11_TEXTURE2D_DESC* desc,
        const D3D11_SUBRESOURCE_DATA* subData,
        ID3D11Texture2D** outTexture)
    {
        if (!device || !desc || !subData || !outTexture) return false;

        __try {
            HRESULT hr = device->CreateTexture2D(desc, subData, outTexture);
            return SUCCEEDED(hr) && (*outTexture != nullptr);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            *outTexture = nullptr;
            return false;
        }
    }

    bool SafeCreateSRV(
        ID3D11Device* device,
        ID3D11Texture2D* texture,
        ID3D11ShaderResourceView** outSrv)
    {
        if (!device || !texture || !outSrv) return false;

        __try {
            HRESULT hr = device->CreateShaderResourceView(texture, nullptr, outSrv);
            return SUCCEEDED(hr) && (*outSrv != nullptr);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            *outSrv = nullptr;
            return false;
        }
    }

} // anonymous namespace


namespace TextureLoader {

    bool LoadTextureFromFile(const char* filename,
        ID3D11ShaderResourceView** out_srv,
        int* out_width,
        int* out_height)
    {
        if (out_srv) *out_srv = nullptr;
        if (out_width) *out_width = 0;
        if (out_height) *out_height = 0;

        if (!filename || !filename[0]) {
            TL_Log("[Tex] empty filename");
            return false;
        }

        // ★ Проверка: D3D device готов?
        if (Hooks::pDevice == nullptr) {
            TL_Log("[Tex] SKIP (pDevice null): %s", filename);
            return false;
        }

        // ★ Try .ico first if extension matches
        const char* ext = strrchr(filename, '.');
        if (ext && _stricmp(ext, ".ico") == 0) {
            return LoadIcoFromFile(filename, out_srv, out_width, out_height);
        }

        // ★ Грузим файл через STB
        int width = 0, height = 0, channels = 0;
        unsigned char* data = nullptr;

        __try {
            data = stbi_load(filename, &width, &height, &channels, 4);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            TL_Log("[Tex] stbi_load EXCEPTION: %s", filename);
            return false;
        }

        if (data == nullptr) {
            TL_Log("[Tex] stbi_load FAIL: %s", filename);
            return false;
        }

        if (width <= 0 || height <= 0) {
            TL_Log("[Tex] bad size (%dx%d): %s", width, height, filename);
            stbi_image_free(data);
            return false;
        }

        // ★ Создаём текстуру
        D3D11_TEXTURE2D_DESC desc = {};
        desc.Width = (UINT)width;
        desc.Height = (UINT)height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.SampleDesc.Quality = 0;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        desc.CPUAccessFlags = 0;
        desc.MiscFlags = 0;

        D3D11_SUBRESOURCE_DATA subData = {};
        subData.pSysMem = data;
        subData.SysMemPitch = (UINT)(width * 4);
        subData.SysMemSlicePitch = 0;

        ID3D11Texture2D* pTexture = nullptr;
        bool ok = SafeCreateTexture(Hooks::pDevice, &desc, &subData, &pTexture);

        stbi_image_free(data);
        data = nullptr;

        if (!ok || !pTexture) {
            TL_Log("[Tex] CreateTexture2D FAIL: %s", filename);
            return false;
        }

        // ★ Создаём SRV
        ID3D11ShaderResourceView* srv = nullptr;
        ok = SafeCreateSRV(Hooks::pDevice, pTexture, &srv);

        pTexture->Release();
        pTexture = nullptr;

        if (!ok || !srv) {
            TL_Log("[Tex] CreateSRV FAIL: %s", filename);
            return false;
        }

        if (out_srv)    *out_srv = srv;
        if (out_width)  *out_width = width;
        if (out_height) *out_height = height;

        TL_Log("[Tex] OK %s (%dx%d)", filename, width, height);
        return true;
    }

    ImTextureID LoadTexture(const char* filename) {
        ID3D11ShaderResourceView* srv = nullptr;
        if (LoadTextureFromFile(filename, &srv, nullptr, nullptr))
            return (ImTextureID)srv;
        return (ImTextureID)0;
    }

} // namespace TextureLoader