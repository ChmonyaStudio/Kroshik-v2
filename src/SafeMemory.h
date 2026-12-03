// SafeMemory.h — v2 (быстрая версия, без VirtualQuery в горячем пути)
#pragma once
#include <Windows.h>
#include <cstdint>
#include <cstring>

// =====================================================================
//  SMem — безопасное чтение памяти
//
//  ПРИНЦИПЫ:
//   1. Read<T> использует __try/__except — быстро (~5ns на вызов)
//   2. VirtualQuery — только в IsReadable / IsValidPtr для редких проверок
//   3. Никаких блокирующих вызовов в горячем пути
// =====================================================================
namespace SMem {

    // -----------------------------------------------------------------
    //  Быстрая проверка указателя (БЕЗ VirtualQuery) — только диапазон
    //  Используй в горячем пути для отсева мусора перед Read.
    // -----------------------------------------------------------------
    inline bool IsHeapPtr(uintptr_t p) {
        if (p < 0x10000) return false;
        if (p > 0x7FFFFFFFFFFFULL) return false;
        return (p & 0x7) == 0;   // указатели выровнены по 8
    }

    // -----------------------------------------------------------------
    //  Медленная проверка через VirtualQuery — только для инициализации
    //  или редких проверок (не в цикле!)
    // -----------------------------------------------------------------
    inline bool IsReadable(uintptr_t addr, size_t size) {
        if (!addr) return false;
        if (addr < 0x10000) return false;
        if (addr > 0x7FFFFFFFFFFFULL) return false;

        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<LPCVOID>(addr),
            &mbi, sizeof(mbi)) == 0)
            return false;

        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;

        uintptr_t regionStart = (uintptr_t)mbi.BaseAddress;
        uintptr_t regionEnd = regionStart + mbi.RegionSize;

        if (addr < regionStart) return false;
        if (addr + size > regionEnd) return false;
        return true;
    }

    // -----------------------------------------------------------------
    //  Read<T> — БЫСТРОЕ чтение через SEH
    //  Гарантированно не крашит — при невалидном адресе вернёт def
    // -----------------------------------------------------------------
    template<typename T>
    inline T Read(uintptr_t addr, T def = T{}) {
        if (!addr) return def;
        __try {
            return *reinterpret_cast<T*>(addr);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return def;
        }
    }

    // -----------------------------------------------------------------
    //  ReadPtr — читаем указатель (то же, что Read<uintptr_t>)
    // -----------------------------------------------------------------
    inline uintptr_t ReadPtr(uintptr_t addr, uintptr_t def = 0) {
        return Read<uintptr_t>(addr, def);
    }

    // -----------------------------------------------------------------
    //  ReadString — безопасное чтение C-строки
    //  Читает байт за байтом с проверкой через SEH каждые N байт
    // -----------------------------------------------------------------
    inline bool ReadString(uintptr_t addr, char* out, size_t maxLen) {
        if (!out || maxLen == 0) return false;
        out[0] = '\0';
        if (!addr) return false;

        __try {
            size_t i = 0;
            for (; i < maxLen - 1; ++i) {
                char c = *reinterpret_cast<const char*>(addr + i);
                out[i] = c;
                if (c == '\0') return true;
            }
            out[maxLen - 1] = '\0';
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            out[0] = '\0';
            return false;
        }
    }

    // -----------------------------------------------------------------
    //  ReadPOD — чтение структуры
    // -----------------------------------------------------------------
    template<typename T>
    inline bool ReadPOD(uintptr_t addr, T& out) {
        if (!addr) return false;
        __try {
            std::memcpy(&out, reinterpret_cast<const void*>(addr), sizeof(T));
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    // -----------------------------------------------------------------
    //  Write<T> — безопасная запись (для anti-flash и т.п.)
    // -----------------------------------------------------------------
    template<typename T>
    inline bool Write(uintptr_t addr, const T& value) {
        if (!addr) return false;
        __try {
            *reinterpret_cast<T*>(addr) = value;
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    // -----------------------------------------------------------------
    //  Запись float — удобный шорткат
    // -----------------------------------------------------------------
    inline bool WriteF32(uintptr_t addr, float v) {
        return Write<float>(addr, v);
    }
    inline bool WriteU32(uintptr_t addr, uint32_t v) {
        return Write<uint32_t>(addr, v);
    }

} // namespace SMem