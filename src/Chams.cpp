// Chams.cpp — v5
#include "Chams.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Menu.h"
#include "ESP.h"
#include "MinHook.h"
#include "Memory.h"

#include <Windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <cstdint>

extern void Log(const char* text);
namespace off = cs2_dumper::offsets::client_dll;

namespace Chams {

    static void L(const char* fmt, ...) {
        char buf[512];
        va_list ap; va_start(ap, fmt);
        _vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, ap);
        va_end(ap);
        Log(buf);
    }

    // ── structs ──────────────────────────────────────────────────
    struct Color_t { uint8_t r, g, b, a; };

    struct CMeshData {
        void* m_pMesh;                      // 0x00
        void* ptr1;                         // 0x08
        char      pad10[0x08];                  // 0x10
        void* m_pSceneAnimatableObject;     // 0x18
        void* m_pMaterial;                  // 0x20
        void* m_pMaterial2;                 // 0x28
        char      pad30[0x10];                  // 0x30
        void* m_pObjectInfo;                // 0x40
        char      pad48[0x08];                  // 0x48
        Color_t   m_Color;                      // 0x50
    };

    struct CKeyValues3 {
        uint64_t pad[0x20];
    };

    struct KV3ID_t {
        const char* name;
        uint64_t a, b;
    };

    class IMemAlloc {
    public:
        virtual void* Alloc(size_t n) = 0;
        virtual void* Realloc(void* p, size_t n) = 0;
        virtual void  Free(void* p) = 0;
    };

    using LoadKV3Fn = bool(__fastcall*)(CKeyValues3*, void*, const char*, const KV3ID_t*, const char*);
    using CreateMaterialFn = void* (__fastcall*)(void*, void**, const char*, CKeyValues3*, unsigned, unsigned);
    using DrawObjectFn = void(__fastcall*)(void*, void*, CMeshData*, int, void*, void*, void*, void*);

    // ── state ────────────────────────────────────────────────────
    static IMemAlloc* g_mem = nullptr;
    static void* g_matVis = nullptr;
    static void* g_matXqz = nullptr;
    static DrawObjectFn     oDrawObject = nullptr;
    static uintptr_t        s_drawAddr = 0;
    static bool             s_ready = false;
    static std::vector<void*> s_kvBufs;

    // owner handle inside CSceneAnimatableObject — несколько кандидатов
    static const uintptr_t kOwnerOffs[] = { 0xB8, 0xD0, 0xE0, 0xF0, 0x30, 0x48, 0x00 };

    // ── helpers ──────────────────────────────────────────────────
    using Memory::IsUserPtr;
    using Memory::IsHeapPtr;
    using Memory::IsReadablePtr;
    using Memory::RawRead;
    using Memory::RawReadPtr;

    static uintptr_t SigScan(const char* modName, const char* pattern) {
        HMODULE mod = GetModuleHandleA(modName);
        if (!mod) return 0;

        auto* dos = (IMAGE_DOS_HEADER*)mod;
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
        auto* nt = (IMAGE_NT_HEADERS*)((uint8_t*)mod + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
        size_t size = nt->OptionalHeader.SizeOfImage;
        if (!size) return 0;

        uint8_t* base = (uint8_t*)mod;

        // Parse pattern to static array (no destructors)
        int bytes[256];
        int byteCount = 0;
        for (const char* p = pattern; *p && byteCount < 256; ) {
            while (*p == ' ') ++p;
            if (!*p) break;
            if (*p == '?') { bytes[byteCount++] = -1; while (*p && *p != ' ') ++p; }
            else {
                char h[3] = { p[0], p[1], 0 };
                bytes[byteCount++] = (int)strtol(h, nullptr, 16);
                p += 2;
            }
        }
        if (byteCount == 0) return 0;

        __try {
            for (size_t i = 0; i + byteCount <= size; ++i) {
                bool ok = true;
                for (int j = 0; j < byteCount; ++j) {
                    if (bytes[j] >= 0 && base[i + j] != (uint8_t)bytes[j]) { ok = false; break; }
                }
                if (ok) return (uintptr_t)(base + i);
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return 0;
        }
        return 0;
    }

    static uintptr_t GetEntByHandle(uintptr_t list, uint32_t h) {
        if (!list || !h || h == 0xFFFFFFFF) return 0;
        int idx = (int)(h & 0x7FFF);
        int chunk = idx / 512, in = idx % 512;
        if (chunk < 0 || chunk >= 64) return 0;
        uintptr_t c = RawReadPtr(list + 0x10 + 8 * chunk, 0);
        if (!IsHeapPtr(c)) return 0;
        return RawReadPtr(c + 0x70 * in, 0);
    }

    static bool IsEnemyPawn(uintptr_t ent) {
        if (!IsHeapPtr(ent)) return false;
        int hp = RawRead<int>(ent + OffsetsEx::BaseEntity::m_iHealth, 0);
        if (hp <= 0 || hp > 100) return false;
        uint8_t life = RawRead<uint8_t>(ent + OffsetsEx::BaseEntity::m_lifeState, 0);
        if (life != 0) return false;
        int team = RawRead<uint8_t>(ent + OffsetsEx::BaseEntity::m_iTeamNum, 0);
        if (team != 2 && team != 3) return false;
        int localTeam = ESP::GetLocalTeam();
        if (localTeam != 0 && team == localTeam) return false;
        // грубый фильтр: есть weapon services
        uintptr_t ws = RawReadPtr(ent + OffsetsEx::BasePlayerPawn::m_pWeaponServices, 0);
        return IsHeapPtr(ws);
    }

    static uintptr_t ResolveOwnerPawn(void* sceneObj) {
        if (!sceneObj) return 0;
        uintptr_t client = (uintptr_t)GetModuleHandleA("client.dll");
        if (!client) return 0;
        uintptr_t list = RawReadPtr(client + off::dwEntityList, 0);
        if (!IsHeapPtr(list)) return 0;

        for (uintptr_t off : kOwnerOffs) {
            uint32_t h = RawRead<uint32_t>((uintptr_t)sceneObj + off, 0);
            if (!h) continue;
            uintptr_t ent = GetEntByHandle(list, h);
            if (IsEnemyPawn(ent)) return ent;
        }
        return 0;
    }

    // ── material ─────────────────────────────────────────────────
    static void* CreateMat(const char* name, bool ignoreZ) {
        if (!g_mem) return nullptr;

        __try {
            L("[Chams] CreateMat: start %s ignoreZ=%d", name, (int)ignoreZ);

            char kv[1024];
            _snprintf_s(kv, sizeof(kv), _TRUNCATE,
                "<!-- kv3 encoding:text:version{e21c7f3c-8a33-41c5-9977-a76d3a32aa0d} "
                "format:generic:version{7412167c-06e9-4698-aff2-e63eb59037e7} -->\n"
                "{\n"
                "  shader = \"csgo_unlitgeneric.vfx\"\n"
                "  F_IGNOREZ = %d\n"
                "  F_DISABLE_Z_WRITE = %d\n"
                "  F_RENDER_BACKFACES = 1\n"
                "  g_vColorTint = [1.0, 1.0, 1.0, 1.0]\n"
                "  g_flOpacityScale = 1.0\n"
                "  F_TRANSLUCENT = 0\n"
                "  F_PAINT_VERTEX_COLORS = 1\n"
                "}\n",
                ignoreZ ? 1 : 0, ignoreZ ? 1 : 0);

            void* buf = g_mem->Alloc(0x200 + sizeof(CKeyValues3));
            if (!buf) { L("[Chams] CreateMat: Alloc failed"); return nullptr; }
            memset(buf, 0, 0x200 + sizeof(CKeyValues3));
            CKeyValues3* kv3 = (CKeyValues3*)((uint8_t*)buf + 0x100);

            // LoadKeyValues3 из tier0 — несколько вариантов сигнатур
            uintptr_t loadFn = 0;
            const char* loadPatterns[] = {
                "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC 30 49 8B D9",
                "40 53 48 83 EC 30 48 8B D9 E8 ? ? ? ? 48 85 C0",
                "48 89 5C 24 ? 48 89 6C 24 ? 57 48 83 EC 20 48 8B D9 48 8B 0D",
                "48 8B C4 53 57 48 83 EC 30 48 8B D9 48 8B 0D"
            };
            for (const char* pat : loadPatterns) {
                L("[Chams] CreateMat: scanning tier0 pattern...");
                loadFn = SigScan("tier0.dll", pat);
                if (loadFn) { L("[Chams] CreateMat: loadFn found at %p", (void*)loadFn); break; }
            }

            // CreateMaterial из materialsystem2 — несколько вариантов
            uintptr_t createFn = 0;
            const char* createPatterns[] = {
                "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC ? 48 8B F9 48 8B 0D",
                "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC ? 48 8B F1 48 8B FA",
                "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 81 EC ? ? ? ? 48 8B 0D",
                "40 53 48 83 EC 30 48 8B D9 48 8B 0D ? ? ? ? 48 85 C9 74 ? 48 8B 01 FF 50 ? 48 8B F8",
                "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 41 56 48 83 EC 30 48 8B 05",
                "48 8B C4 48 89 58 ? 48 89 68 ? 48 89 70 ? 57 48 83 EC 30 48 8B F9 48 8B 0D",
                "40 53 48 83 EC 30 48 8B D9 48 8B 0D ? ? ? ? 48 85 C9 74 ? 48 8B 01 FF 50 ? 48 8B F8 48 8B C8",
                "48 83 EC 28 48 8B 0D ? ? ? ? 48 85 C9 74 ? 48 8B 01 FF 50 ? 48 85 C0 74 ? 48 8B C8"
            };
            for (const char* pat : createPatterns) {
                L("[Chams] CreateMat: scanning materialsystem2 pattern...");
                createFn = SigScan("materialsystem2.dll", pat);
                if (createFn) { L("[Chams] CreateMat: createFn found at %p", (void*)createFn); break; }
            }

            if (!loadFn || !createFn) {
                L("[Chams] CreateMat: sig fail load=%p create=%p", (void*)loadFn, (void*)createFn);
                g_mem->Free(buf);
                return nullptr;
            }

            KV3ID_t id{ "generic", 0x469806E97412167CULL, 0xE73790B53EE6F2AFULL };
            auto LoadKV3 = (LoadKV3Fn)loadFn;
            L("[Chams] CreateMat: calling LoadKV3 (unlitgeneric)...");
            if (!LoadKV3(kv3, nullptr, kv, &id, nullptr)) {
                L("[Chams] CreateMat: LoadKV3 unlit failed, trying effects shader...");
                // fallback effects shader
                _snprintf_s(kv, sizeof(kv), _TRUNCATE,
                    "<!-- kv3 encoding:text:version{e21c7f3c-8a33-41c5-9977-a76d3a32aa0d} "
                    "format:generic:version{7412167c-06e9-4698-aff2-e63eb59037e7} -->\n"
                    "{\n"
                    "  shader = \"csgo_effects.vfx\"\n"
                    "  g_tColor = resource:\"materials/dev/primary_white_color_tga_21186c76.vtex\"\n"
                    "  g_flColorBoost = 30\n"
                    "  g_flOpacityScale = 1.0\n"
                    "  F_IGNOREZ = %d\n"
                    "  F_DISABLE_Z_BUFFERING = %d\n"
                    "  F_RENDER_BACKFACES = 1\n"
                    "  F_TRANSLUCENT = 1\n"
                    "  F_ADDITIVE_BLEND = 1\n"
                    "  g_vColorTint = [1.0, 1.0, 1.0]\n"
                    "}\n",
                    ignoreZ ? 1 : 0, ignoreZ ? 1 : 0);
                L("[Chams] CreateMat: calling LoadKV3 (effects)...");
                if (!LoadKV3(kv3, nullptr, kv, &id, nullptr)) {
                    L("[Chams] CreateMat: LoadKV3 failed for %s", name);
                    g_mem->Free(buf);
                    return nullptr;
                }
            }

            void* mat = nullptr;
            auto CreateMaterial = (CreateMaterialFn)createFn;
            L("[Chams] CreateMat: calling CreateMaterial...");
            __try {
                CreateMaterial(nullptr, &mat, name, kv3, 0, 1);
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                L("[Chams] CreateMat: CreateMaterial EXCEPTION for %s", name);
                g_mem->Free(buf);
                return nullptr;
            }

            if (!mat) {
                L("[Chams] CreateMat: CreateMaterial returned null (%s)", name);
                g_mem->Free(buf);
                return nullptr;
            }

            s_kvBufs.push_back(buf);
            L("[Chams] CreateMat: material OK: %s ignoreZ=%d mat=%p", name, (int)ignoreZ, mat);
            return mat;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            L("[Chams] CreateMat: UNHANDLED EXCEPTION for %s", name);
            return nullptr;
        }
    }

    // ── DrawObject hook ──────────────────────────────────────────
    static void __fastcall hkDrawObject(
        void* a1, void* a2, CMeshData* data, int count,
        void* a5, void* a6, void* a7, void* a8)
    {
        if (!oDrawObject) return;

        if (!Menu::ESP::Chams || !g_matVis || !g_matXqz || !data || count <= 0) {
            oDrawObject(a1, a2, data, count, a5, a6, a7, a8);
            return;
        }

        __try {
            bool hit = false;
            for (int i = 0; i < count; ++i) {
                if (!data[i].m_pSceneAnimatableObject) continue;
                if (ResolveOwnerPawn(data[i].m_pSceneAnimatableObject)) {
                    hit = true;
                    break;
                }
            }

            if (!hit) {
                oDrawObject(a1, a2, data, count, a5, a6, a7, a8);
                return;
            }

            auto setMat = [&](void* mat, const float* rgba) {
                for (int i = 0; i < count; ++i) {
                    data[i].m_pMaterial = mat;
                    data[i].m_pMaterial2 = mat;
                    data[i].m_Color.r = (uint8_t)(rgba[0] * 255.f);
                    data[i].m_Color.g = (uint8_t)(rgba[1] * 255.f);
                    data[i].m_Color.b = (uint8_t)(rgba[2] * 255.f);
                    data[i].m_Color.a = (uint8_t)(rgba[3] * 255.f);
                }
                };

            // pass 1 — через стены
            static float xqz[4] = { 1.f, 1.f, 1.f, 1.f };
            if (Menu::ESP::ChamsOccludedColor[3] > 0.01f) {
                xqz[0] = Menu::ESP::ChamsOccludedColor[0];
                xqz[1] = Menu::ESP::ChamsOccludedColor[1];
                xqz[2] = Menu::ESP::ChamsOccludedColor[2];
                xqz[3] = Menu::ESP::ChamsOccludedColor[3];
            }
            setMat(g_matXqz, xqz);
            oDrawObject(a1, a2, data, count, a5, a6, a7, a8);

            // pass 2 — видимые
            static float vis[4] = { 1.f, 1.f, 1.f, 1.f };
            if (Menu::ESP::ChamsColor[3] > 0.01f) {
                vis[0] = Menu::ESP::ChamsColor[0];
                vis[1] = Menu::ESP::ChamsColor[1];
                vis[2] = Menu::ESP::ChamsColor[2];
                vis[3] = Menu::ESP::ChamsColor[3];
            }
            setMat(g_matVis, vis);
            oDrawObject(a1, a2, data, count, a5, a6, a7, a8);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            oDrawObject(a1, a2, data, count, a5, a6, a7, a8);
        }
    }

    // ── init ─────────────────────────────────────────────────────
    void Init() {
        L("[Chams] Init v5 (stubbed)");
        s_ready = false; // Disabled — not used
    }

    void Shutdown() {
        if (s_drawAddr) {
            MH_DisableHook((void*)s_drawAddr);
            MH_RemoveHook((void*)s_drawAddr);
            s_drawAddr = 0;
            oDrawObject = nullptr;
        }
        for (void* b : s_kvBufs)
            if (g_mem) g_mem->Free(b);
        s_kvBufs.clear();
        g_matVis = g_matXqz = nullptr;
        s_ready = false;
    }

    void Render() {}
    bool IsReady() { return s_ready; }

} // namespace Chams