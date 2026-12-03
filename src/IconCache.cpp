// IconCache.cpp
#include "IconCache.h"
#include "SvgLoader.h"
#include "TextureLoader.h"

#include <string>
#include <unordered_map>
#include <Windows.h>
#include <cstdio>

extern void Log(const char* text);

namespace IconCache {

    struct Entry {
        ImTextureID tex = 0;
        bool        tried = false;
    };

    static std::unordered_map<std::string, Entry> s_cache;
    static const char* kBasePath = "C:\\kroshikv2\\assets\\icons\\";

    static ImTextureID LoadInternal(const std::string& key,
        const char* name,
        int size)
    {
        auto it = s_cache.find(key);
        if (it != s_cache.end() && it->second.tried) {
            return it->second.tex;
        }

        Entry& e = s_cache[key];
        if (e.tried) return e.tex;
        e.tried = true;

        // ─── 1. ICO (priority for logo) ───
        {
            std::string icoPath = std::string(kBasePath) + name + ".ico";
            if (GetFileAttributesA(icoPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
                e.tex = TextureLoader::LoadTexture(icoPath.c_str());
                if (e.tex) {
                    char buf[256];
                    snprintf(buf, sizeof(buf), "[Icon] ICO: %s", name);
                    Log(buf);
                    return e.tex;
                }
            }
        }

        // ─── 2. SVG ───
        {
            std::string svgPath = std::string(kBasePath) + name + ".svg";
            if (GetFileAttributesA(svgPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
                e.tex = SvgLoader::LoadSvg(svgPath.c_str(), size, size);
                if (e.tex) {
                    char buf[256];
                    snprintf(buf, sizeof(buf), "[Icon] SVG: %s", name);
                    Log(buf);
                    return e.tex;
                }
            }
        }

        // ─── 3. PNG (fallback) ───
        {
            std::string pngPath = std::string(kBasePath) + name + ".png";
            if (GetFileAttributesA(pngPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
                e.tex = TextureLoader::LoadTexture(pngPath.c_str());
                if (e.tex) {
                    char buf[256];
                    snprintf(buf, sizeof(buf), "[Icon] PNG: %s", name);
                    Log(buf);
                    return e.tex;
                }
            }
        }

        char buf[256];
        snprintf(buf, sizeof(buf), "[Icon] NOT FOUND: %s", name);
        Log(buf);
        return 0;
    }

    ImTextureID Get(const char* name, int size) {
        if (!name || !name[0]) return 0;
        char key[128];
        snprintf(key, sizeof(key), "%s_%d", name, size);
        return LoadInternal(key, name, size);
    }

    void Preload(const char* name, int size) { Get(name, size); }

    void PreloadAll(const char* const* names, int count, int size) {
        if (!names) return;
        for (int i = 0; i < count; i++) Get(names[i], size);
    }

    void Shutdown() {
        for (auto& kv : s_cache) {
            if (kv.second.tex) {
                ID3D11ShaderResourceView* srv =
                    reinterpret_cast<ID3D11ShaderResourceView*>(kv.second.tex);
                if (srv) srv->Release();
            }
        }
        s_cache.clear();
        Log("[IconCache] Shutdown");
    }

} // namespace IconCache