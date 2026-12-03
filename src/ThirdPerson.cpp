// ThirdPerson.cpp — v10 (SEH isolated, no mix with C++ objects)
#include "ThirdPerson.h"
#include "Menu.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Vector.h"
#include "safetyhook.hpp"

#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstring>

extern void Log(const char* text);
namespace off = cs2_dumper::offsets::client_dll;

namespace ThirdPerson {

    static constexpr uintptr_t kOriginOffset = 0x04A0;
    static constexpr uintptr_t kAnglesOffset = 0x04B8;

    static SafetyHookInline s_hook{};
    static void*  s_target = nullptr;
    static bool   s_active = false;
    static float  s_dist = 120.f;
    static float  s_height = 15.f;
    static int    s_currentVt = -1;

    static void L(const char* fmt, ...) {
        char buf[512];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        Log(buf);
    }

    // ========== Чистые SEH-функции (без C++ объектов) ==========
    static float SafeReadFloat(uintptr_t addr) {
        __try { return *reinterpret_cast<float*>(addr); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return 0.f; }
    }

    static void SafeWriteFloat(uintptr_t addr, float v) {
        __try { *reinterpret_cast<float*>(addr) = v; }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    static bool SafeWriteBool(uintptr_t addr, bool v) {
        __try { *reinterpret_cast<bool*>(addr) = v; return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    static bool SafeReadBytes(void* addr, void* out, size_t size) {
        __try {
            memcpy(out, addr, size);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    static uintptr_t SafeReadPtr(uintptr_t addr) {
        __try { return *reinterpret_cast<uintptr_t*>(addr); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
    }

    static uintptr_t ClientBase() {
        static uintptr_t c = 0;
        if (!c) c = reinterpret_cast<uintptr_t>(GetModuleHandleA("client.dll"));
        return c;
    }

    // ========== Хук ==========
    using RenderViewFn = void(__fastcall*)(void* thisptr, void* view, int flags);

    static void __fastcall hkRenderView(void* thisptr, void* view, int flags) {
        if (s_hook)
            s_hook.call<void>(thisptr, view, flags);

        if (!s_active || !view)
            return;

        uintptr_t base = reinterpret_cast<uintptr_t>(view);

        float ox = SafeReadFloat(base + kOriginOffset + 0);
        float oy = SafeReadFloat(base + kOriginOffset + 4);
        float oz = SafeReadFloat(base + kOriginOffset + 8);
        float pitch = SafeReadFloat(base + kAnglesOffset + 0);
        float yaw = SafeReadFloat(base + kAnglesOffset + 4);

        if (ox < -16000.f || ox > 16000.f) return;
        if (oy < -16000.f || oy > 16000.f) return;
        if (oz < -2000.f  || oz > 4000.f)  return;
        if (pitch < -90.f || pitch > 90.f) return;

        float p = pitch * (3.14159265f / 180.f);
        float y = yaw   * (3.14159265f / 180.f);

        float fx = cosf(p) * cosf(y);
        float fy = cosf(p) * sinf(y);
        float fz = -sinf(p);

        SafeWriteFloat(base + kOriginOffset + 0, ox - fx * s_dist);
        SafeWriteFloat(base + kOriginOffset + 4, oy - fy * s_dist);
        SafeWriteFloat(base + kOriginOffset + 8, oz - fz * s_dist + s_height);
    }

    static void Unhook() {
        if (s_hook) {
            s_hook.reset();
            s_hook = {};
        }
        s_target = nullptr;
        s_currentVt = -1;
    }

    static bool HookRenderView() {
        Unhook();

        uintptr_t client = ClientBase();
        if (!client) return false;

        uintptr_t viewRenderPtr = SafeReadPtr(client + off::dwViewRender);
        if (viewRenderPtr < 0x10000) return false;

        void** vt = reinterpret_cast<void**>(SafeReadPtr(viewRenderPtr));
        if (!vt) return false;

        for (int idx = 3; idx <= 16; ++idx) {
            void* fn = nullptr;
            // читаем указатель без C++ объектов
            uintptr_t fnAddr = SafeReadPtr(reinterpret_cast<uintptr_t>(vt) + idx * sizeof(void*));
            if (fnAddr < 0x10000) continue;
            fn = reinterpret_cast<void*>(fnAddr);

            uint8_t b[8] = {};
            if (!SafeReadBytes(fn, b, 8)) continue;

            if (b[0] == 0xC3 || b[0] == 0xCC || b[0] == 0xE9) continue;
            if (b[0] == 0x48 && b[1] == 0xFF && b[2] == 0x25) continue;

            // create_inline может кидать C++ исключения — здесь НЕТ __try
            s_hook = safetyhook::create_inline(fn, reinterpret_cast<void*>(&hkRenderView));
            if (s_hook) {
                s_currentVt = idx;
                s_target = fn;
                L("[3P] hooked RenderView vt[%d] = 0x%llX", idx, (unsigned long long)fnAddr);
                return true;
            }
        }

        L("[3P] failed to find suitable RenderView");
        return false;
    }

    static void SetInputThirdPerson(bool on) {
        uintptr_t client = ClientBase();
        if (!client) return;

        uintptr_t input = SafeReadPtr(client + off::dwCSGOInput);
        if (input < 0x10000) return;

        SafeWriteBool(input + 0x251, on);
        SafeWriteBool(input + 0x229, on);
        SafeWriteFloat(input + 0x260, s_dist);
    }

    bool Init() {
        L("[3P] ============ INIT v10 ============");
        if (!HookRenderView()) {
            L("[3P] RenderView hook failed");
            return false;
        }
        L("[3P] ready");
        return true;
    }

    void Run() {
        float menuDist = Menu::Misc::ThirdPersonDist;
        if (menuDist <= 0.f) {
            if (s_active) {
                s_active = false;
                SetInputThirdPerson(false);
                L("[3P] OFF (dist <= 0)");
            }
            return;
        }

        s_dist = menuDist;
        s_height = Menu::Misc::ThirdPersonHeight;

        bool key = (GetAsyncKeyState(Menu::Misc::ThirdPersonKey) & 0x8000) != 0;
        static bool prevKey = false;

        if (key && !prevKey) {
            s_active = !s_active;
            SetInputThirdPerson(s_active);
            L(s_active ? "[3P] ON" : "[3P] OFF");
        }
        prevKey = key;

        if (s_active)
            SetInputThirdPerson(true);
    }

    void Shutdown() {
        SetInputThirdPerson(false);
        Unhook();
        s_active = false;
    }

    void SetActive(bool on) {
        s_active = on;
        SetInputThirdPerson(on);
    }

    bool IsActive() {
        return s_active;
    }

} // namespace ThirdPerson