#include "Unload.h"
#include "AI/MenuAI.h"
#include <winternl.h>
#include <TlHelp32.h>

// =====================================================================
//  PEB / LDR структуры (расширенные)
// =====================================================================
typedef struct _PEB_LDR_DATA_EX {
    BYTE       Reserved1[8];
    PVOID      Reserved2[3];
    LIST_ENTRY InMemoryOrderModuleList;
} PEB_LDR_DATA_EX, * PPEB_LDR_DATA_EX;

typedef struct _LDR_DATA_TABLE_ENTRY_EX {
    LIST_ENTRY     InLoadOrderLinks;
    LIST_ENTRY     InMemoryOrderLinks;
    LIST_ENTRY     InInitializationOrderLinks;
    PVOID          DllBase;
    PVOID          EntryPoint;
    ULONG          SizeOfImage;
    UNICODE_STRING FullDllName;
    UNICODE_STRING BaseDllName;
    ULONG          Flags;
    USHORT         LoadCount;
    USHORT         TlsIndex;
    LIST_ENTRY     HashLinks;
    ULONG          TimeDateStamp;
} LDR_DATA_TABLE_ENTRY_EX, * PLDR_DATA_TABLE_ENTRY_EX;

// =====================================================================
//  STATE
// =====================================================================
namespace Unload {
    static HMODULE    g_hModule = nullptr;
    static CleanupFn  g_Cleanup = nullptr;
    static volatile LONG g_Unloading = 0;

    void SetModule(HMODULE h) { g_hModule = h; }
    HMODULE GetModule() { return g_hModule; }
    void RegisterCleanup(CleanupFn fn) { g_Cleanup = fn; }

    // -----------------------------------------------------------------
    //  Скрытие модуля из PEB->Ldr (EnumProcessModules / GetModuleHandle)
    // -----------------------------------------------------------------
    void HideFromPEB(HMODULE hMod) {
        if (!hMod) return;

        PPEB peb = (PPEB)__readgsqword(0x60);
        if (!peb || !peb->Ldr) return;

        PPEB_LDR_DATA_EX ldr = (PPEB_LDR_DATA_EX)peb->Ldr;
        PLIST_ENTRY head = &ldr->InMemoryOrderModuleList;
        PLIST_ENTRY curr = head->Flink;

        while (curr && curr != head) {
            PLDR_DATA_TABLE_ENTRY_EX entry = CONTAINING_RECORD(
                curr, LDR_DATA_TABLE_ENTRY_EX, InMemoryOrderLinks);

            if (entry->DllBase == hMod) {
                // Отцепляем от LDR списка
                entry->InMemoryOrderLinks.Blink->Flink = entry->InMemoryOrderLinks.Flink;
                entry->InMemoryOrderLinks.Flink->Blink = entry->InMemoryOrderLinks.Blink;

                // Обнуляем имена (скрываем от tool-ов, которые читают BaseDllName)
                if (entry->BaseDllName.Buffer) {
                    RtlSecureZeroMemory(entry->BaseDllName.Buffer, entry->BaseDllName.Length);
                    entry->BaseDllName.Length = 0;
                    entry->BaseDllName.MaximumLength = 0;
                }
                if (entry->FullDllName.Buffer) {
                    RtlSecureZeroMemory(entry->FullDllName.Buffer, entry->FullDllName.Length);
                    entry->FullDllName.Length = 0;
                    entry->FullDllName.MaximumLength = 0;
                }

                entry->DllBase = nullptr;
                entry->SizeOfImage = 0;
                return;
            }
            curr = curr->Flink;
        }
    }

    // -----------------------------------------------------------------
    //  Затирание PE заголовков (сигнатура DLL становится невалидной)
    //  ВНИМАНИЕ: делать ПОСЛЕ всех операций, требующих GetProcAddress
    // -----------------------------------------------------------------
    void WipePEHeaders(HMODULE hMod) {
        if (!hMod) return;

        PBYTE base = (PBYTE)hMod;
        DWORD oldProt = 0;
        if (VirtualProtect(base, 0x1000, PAGE_READWRITE, &oldProt)) {
            RtlSecureZeroMemory(base, 0x1000);
            VirtualProtect(base, 0x1000, oldProt, &oldProt);
        }
    }

    // -----------------------------------------------------------------
    //  Поток выгрузки
    // -----------------------------------------------------------------
    static DWORD WINAPI UnloadThread(LPVOID) {
        HMODULE self = g_hModule;

        // 1. Коллбэк пользователя (снятие хуков, отмена потоков, удаление окна)
        if (g_Cleanup) {
            __try { g_Cleanup(); }
            __except (EXCEPTION_EXECUTE_HANDLER) { /* ignore */ }
        }

        // 2. Даём потокам время завершиться
        Sleep(150);

        // 3. Убираем из LDR (скрываем от EnumProcessModules)
        HideFromPEB(self);

        // 4. Затираем PE заголовки (сигнатура скомпрометирована)
        WipePEHeaders(self);

        // 5. Небольшая задержка чтобы VirtualProtect применился
        Sleep(50);

        Menu::AI::Shutdown();

        // 6. Само-выгрузка: FreeLibrary + TerminateThread(текущий)
        if (self) FreeLibraryAndExitThread(self, 0);
        return 0;
    }

    // -----------------------------------------------------------------
    //  Public
    // -----------------------------------------------------------------
    void Unload() {
        // Защита от двойного вызова
        if (InterlockedCompareExchange(&g_Unloading, 1, 0) != 0) return;

        if (!g_hModule) {
            // Пытаемся достать свой HMODULE через адрес функции
            HMODULE h = nullptr;
            GetModuleHandleExA(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                (LPCSTR)&Unload, &h);
            g_hModule = h;
        }

        // Всё в фоновом потоке — UI не морозится
        HANDLE th = CreateThread(nullptr, 0, UnloadThread, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    }
}