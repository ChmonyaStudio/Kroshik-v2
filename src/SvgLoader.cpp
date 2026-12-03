// SvgLoader.cpp
#define _CRT_SECURE_NO_WARNINGS

#include "SvgLoader.h"
#include "Hooks.h"

// nanosvg — implementation ТОЛЬКО в одном .cpp
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvg.h"
#include "nanosvgrast.h"

#include <Windows.h>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>

extern void Log(const char* text);

namespace SvgLoader {

    static void SL_Log(const char* fmt, ...) {
        char buf[512];
        va_list ap; va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        Log(buf);
    }

    // =====================================================================
    //  ЧИСТЫЕ C-ФУНКЦИИ (без C++ объектов → можно __try)
    // =====================================================================
    static bool SafeCreateTexture(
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

    static bool SafeCreateSRV(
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

    // ★ Парсинг SVG — чистая C-функция
    static NSVGimage* SafeParseSvg(const char* filename) {
        NSVGimage* image = nullptr;
        __try {
            image = nsvgParseFromFile(filename, "px", 96.0f);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            image = nullptr;
        }
        return image;
    }

    // ★ Растеризация SVG — чистая C-функция
    // pixels — уже выделен через malloc (без std::vector)
    static bool SafeRasterizeSvg(
        NSVGrasterizer* rasterizer,
        NSVGimage* image,
        float           offsetX,
        float           offsetY,
        float           scale,
        unsigned char* pixels,
        int             width,
        int             height)
    {
        if (!rasterizer || !image || !pixels) return false;
        __try {
            nsvgRasterize(rasterizer, image, offsetX, offsetY, scale,
                pixels, width, height, width * 4);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    // =====================================================================
    //  PUBLIC
    // =====================================================================
    ImTextureID LoadSvg(const char* filename, int width, int height) {
        if (!filename || !filename[0]) return (ImTextureID)0;
        if (Hooks::pDevice == nullptr) {
            SL_Log("[SVG] pDevice null, skip: %s", filename);
            return (ImTextureID)0;
        }
        if (width <= 0 || height <= 0) return (ImTextureID)0;

        // ── Парсим SVG
        NSVGimage* image = SafeParseSvg(filename);
        if (image == nullptr) {
            SL_Log("[SVG] parse FAIL: %s", filename);
            return (ImTextureID)0;
        }

        // ── Создаём rasterizer
        NSVGrasterizer* rasterizer = nsvgCreateRasterizer();
        if (rasterizer == nullptr) {
            nsvgDelete(image);
            SL_Log("[SVG] rasterizer FAIL: %s", filename);
            return (ImTextureID)0;
        }

        // ★ malloc вместо std::vector — чтобы можно было __try
        size_t pixelBytes = (size_t)width * height * 4;
        unsigned char* pixels = (unsigned char*)malloc(pixelBytes);
        if (pixels == nullptr) {
            nsvgDeleteRasterizer(rasterizer);
            nsvgDelete(image);
            SL_Log("[SVG] malloc FAIL: %s", filename);
            return (ImTextureID)0;
        }
        memset(pixels, 0, pixelBytes);

        // ── Считаем масштаб
        float scaleX = (float)width / image->width;
        float scaleY = (float)height / image->height;
        float scale = (scaleX < scaleY) ? scaleX : scaleY;

        float offsetX = (width - image->width * scale) * 0.5f;
        float offsetY = (height - image->height * scale) * 0.5f;

        // ── Растеризуем
        bool rasterOk = SafeRasterizeSvg(rasterizer, image,
            offsetX, offsetY, scale,
            pixels, width, height);

        nsvgDeleteRasterizer(rasterizer);
        nsvgDelete(image);
        rasterizer = nullptr;
        image = nullptr;

        if (!rasterOk) {
            free(pixels);
            SL_Log("[SVG] rasterize FAIL: %s", filename);
            return (ImTextureID)0;
        }

        // ── Создаём текстуру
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

        D3D11_SUBRESOURCE_DATA subData = {};
        subData.pSysMem = pixels;
        subData.SysMemPitch = (UINT)(width * 4);

        ID3D11Texture2D* pTexture = nullptr;
        bool texOk = SafeCreateTexture(Hooks::pDevice, &desc, &subData, &pTexture);

        free(pixels);
        pixels = nullptr;

        if (!texOk || !pTexture) {
            SL_Log("[SVG] CreateTexture2D FAIL: %s", filename);
            return (ImTextureID)0;
        }

        // ── Создаём SRV
        ID3D11ShaderResourceView* srv = nullptr;
        bool srvOk = SafeCreateSRV(Hooks::pDevice, pTexture, &srv);

        pTexture->Release();
        pTexture = nullptr;

        if (!srvOk || !srv) {
            SL_Log("[SVG] CreateSRV FAIL: %s", filename);
            return (ImTextureID)0;
        }

        SL_Log("[SVG] OK %s (%dx%d)", filename, width, height);
        return (ImTextureID)srv;
    }

    void Shutdown() {}

} // namespace SvgLoader