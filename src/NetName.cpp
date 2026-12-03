// NetName.cpp — v9 (throttled setinfo, safe round detect)
// - Source2EngineToClient001 через CreateInterface
// - setinfo name ТОЛЬКО при реальной смене (throttle 2.5s)
// - Не триггерит ClientCmd если имя не изменилось
// - Локальный патч контроллера всегда (для killfeed)
#include "NetName.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include <Windows.h>
#include <cstring>
#include <cstdio>
#include <mutex>
#include <string>

extern void Log(const char* text);

static std::string   s_spoofName;
static bool          s_spoofEnabled = false;
static std::mutex    s_spoofMutex;

static void* s_engineClient = nullptr;
static void** s_engineVtable = nullptr;
static int           s_clientCmdIdx = -1;
static bool          s_initFailed = false;
static DWORD         s_lastInitTry = 0;

// ★ Throttle для setinfo
static DWORD         s_lastSetinfo = 0;
static char          s_lastSetinfoName[64] = {};

// ================================================================
//  PUBLIC API
// ================================================================
void NetName::SetName(const std::string& name) {
    std::lock_guard<std::mutex> lk(s_spoofMutex);
    s_spoofName = name;
}
std::string NetName::GetName() {
    std::lock_guard<std::mutex> lk(s_spoofMutex);
    return s_spoofName;
}
void NetName::SetEnabled(bool enabled) { s_spoofEnabled = enabled; }
bool NetName::IsEnabled() { return s_spoofEnabled; }
bool NetName::IsInitialized() {
    return s_engineClient != nullptr && s_engineVtable != nullptr
        && s_clientCmdIdx >= 0;
}

// ================================================================
//  SAFE CALLS
// ================================================================
#pragma optimize("", off)

static __declspec(noinline)
bool SafeReadPtr(uintptr_t addr, void** out) {
    __try { *out = *reinterpret_cast<void**>(addr); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

using CreateInterfaceFn_t = void* (__cdecl*)(const char* name, int* rc);
using ClientCmdFn_t = void(__fastcall*)(void* self, const char* cmd);

static __declspec(noinline)
void* SafeCallCI(CreateInterfaceFn_t fn, const char* name, int* rc) {
    __try { return fn(name, rc); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

static __declspec(noinline)
bool SafeCallClientCmd(void* self, ClientCmdFn_t fn, const char* cmd) {
    __try { fn(self, cmd); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

#pragma optimize("", on)

// ================================================================
//  VALIDATE
// ================================================================
static bool ValidateClientCmdFn(void* fn) {
    if (!fn) return false;
    HMODULE hEng = GetModuleHandleA("engine2.dll");
    if (!hEng) return false;
    uintptr_t lo = (uintptr_t)hEng;
    uintptr_t hi = lo + 0x4000000;
    uintptr_t fa = (uintptr_t)fn;
    if (fa < lo || fa > hi) return false;
    const unsigned char* code = (const unsigned char*)fn;
    __try {
        if (code[0] == 0xC3) return false;
        if (code[0] == 0x33 && code[1] == 0xC0 && code[2] == 0xC3) return false;
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// ================================================================
//  RESOLVE IVEngineClient
// ================================================================
static bool ResolveEngineClient() {
    if (s_engineClient && s_engineVtable) return true;
    if (s_initFailed) return false;

    HMODULE hEng = GetModuleHandleA("engine2.dll");
    if (!hEng) { s_initFailed = true; return false; }
    uintptr_t engLo = (uintptr_t)hEng;
    uintptr_t engHi = engLo + 0x4000000;

    const char* dlls[] = { "tier0.dll", "engine2.dll" };
    const char* names[] = {
        "Source2EngineToClient001",
        "VEngineClient014",
        "Source2EngineToClient002",
    };

    for (const char* dll : dlls) {
        HMODULE h = GetModuleHandleA(dll);
        if (!h) continue;

        CreateInterfaceFn_t ci =
            (CreateInterfaceFn_t)GetProcAddress(h, "CreateInterface");
        if (!ci) continue;

        for (const char* name : names) {
            int rc = 0;
            void* eng = SafeCallCI(ci, name, &rc);
            if (!eng) continue;

            void* vtable = nullptr;
            if (!SafeReadPtr((uintptr_t)eng, &vtable) || !vtable) continue;

            int codePtrs = 0;
            for (int k = 0; k < 64; k++) {
                void* fn = nullptr;
                __try { fn = ((void**)vtable)[k]; }
                __except (EXCEPTION_EXECUTE_HANDLER) { continue; }
                uintptr_t fa = (uintptr_t)fn;
                if (fa >= engLo && fa <= engHi) {
                    const unsigned char* code = (const unsigned char*)fa;
                    __try {
                        if (code[0] != 0x00 && code[0] != 0xCC && code[0] != 0xC3)
                            codePtrs++;
                    }
                    __except (EXCEPTION_EXECUTE_HANDLER) {}
                }
            }
            if (codePtrs < 30) continue;

            void* fn110 = nullptr;
            void* fn109 = nullptr;
            __try { fn110 = ((void**)vtable)[110]; }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
            __try { fn109 = ((void**)vtable)[109]; }
            __except (EXCEPTION_EXECUTE_HANDLER) {}

            int cmdIdx = -1;
            if (ValidateClientCmdFn(fn110)) cmdIdx = 110;
            else if (ValidateClientCmdFn(fn109)) cmdIdx = 109;

            if (cmdIdx < 0) continue;

            s_engineClient = eng;
            s_engineVtable = (void**)vtable;
            s_clientCmdIdx = cmdIdx;

            char buf[256];
            snprintf(buf, sizeof(buf),
                "[NetName] IVEngineClient via %s ('%s') cmdIdx=%d codePtrs=%d",
                dll, name, cmdIdx, codePtrs);
            Log(buf);
            return true;
        }
    }

    Log("[NetName] IVEngineClient NOT resolved");
    s_initFailed = true;
    return false;
}

// ================================================================
//  LOCAL CONTROLLER PATCH
// ================================================================
static void PatchLocalControllerName(const char* name) {
    HMODULE hClient = GetModuleHandleA("client.dll");
    if (!hClient) return;
    uintptr_t ctl = 0;
    if (!SafeReadPtr((uintptr_t)hClient
        + cs2_dumper::offsets::client_dll::dwLocalPlayerController,
        (void**)&ctl) || !ctl || ctl < 0x10000) return;

    void* strPtr = nullptr;
    if (SafeReadPtr(ctl + OffsetsEx::PlayerController::m_sSanitizedPlayerName,
        &strPtr) && strPtr) {
        __try {
            char* dst = (char*)strPtr;
            size_t n = strlen(name);
            if (n > 63) n = 63;
            memcpy(dst, name, n);
            dst[n] = 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
}

// ================================================================
//  INIT
// ================================================================
void NetName::Init() {
    if (IsInitialized()) return;
    if (s_initFailed) return;

    DWORD now = GetTickCount();
    if (s_lastInitTry && now - s_lastInitTry < 3000) return;
    s_lastInitTry = now;

    if (!ResolveEngineClient()) return;
    Log("[NetName] INIT DONE");
}

// ================================================================
//  APPLY — с throttle и проверкой "имя изменилось?"
// ================================================================
extern "C" void NetNameApply(const char* name) {
    if (!name || !*name) return;

    // ★ Всегда локально — быстро, без ClientCmd
    PatchLocalControllerName(name);

    // ★ Если имя не изменилось за последние 2.5 сек — НЕ трогаем ClientCmd
    DWORD now = GetTickCount();
    if (strcmp(s_lastSetinfoName, name) == 0 && now - s_lastSetinfo < 2500)
        return;

    if (!NetName::IsInitialized()) {
        NetName::Init();
        if (!NetName::IsInitialized()) return;
    }

    // ★ Trottle: не чаще 1 раза в 1.5 сек
    if (now - s_lastSetinfo < 1500) return;
    s_lastSetinfo = now;
    strncpy_s(s_lastSetinfoName, name, _TRUNCATE);

    void* fn = nullptr;
    __try { fn = s_engineVtable[s_clientCmdIdx]; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return; }
    if (!fn) return;

    // Экранируем кавычки
    char cmd[512], safe[256];
    size_t j = 0;
    for (size_t i = 0; name[i] && j < sizeof(safe) - 2; ++i) {
        if (name[i] == '"') { safe[j++] = '\\'; safe[j++] = '"'; }
        else safe[j++] = name[i];
    }
    safe[j] = 0;
    snprintf(cmd, sizeof(cmd), "setinfo name \"%s\"", safe);

    SafeCallClientCmd(s_engineClient, (ClientCmdFn_t)fn, cmd);
}