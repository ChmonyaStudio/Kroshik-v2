// Memory.h — Shared memory utilities (optimized)
#pragma once
#include <Windows.h>
#include <cstdint>

namespace Memory {

    // Check if pointer is in user space
    inline bool IsUserPtr(uintptr_t p) {
        if (p < 0x10000) return false;
        if (p > 0x7FFFFFFFFFFFULL) return false;
        return true;
    }

    // Check if pointer looks like a heap allocation (aligned)
    inline bool IsHeapPtr(uintptr_t p) {
        if (!IsUserPtr(p)) return false;
        if ((p & 0x7) != 0) return false;
        return true;
    }

    // Per-address readable check via VirtualQuery (no full address-space scan)
    inline bool IsReadablePtr(uintptr_t p) {
        if (!p || p < 0x10000 || p > 0x7FFFFFFFFFFFULL) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<LPCVOID>(p), &mbi, sizeof(mbi)))
            return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
        if (!(mbi.Protect & (PAGE_READWRITE | PAGE_READONLY | PAGE_EXECUTE_READ |
            PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
            return false;
        return true;
    }

    inline void RefreshReadableRegions() {}

    // Safe memory read with validation + SEH
    template <typename T>
    inline T RawRead(uintptr_t addr, T def = T{}) {
        if (!addr) return def;
        if (!IsReadablePtr(addr)) return def;
        __try { return *reinterpret_cast<T*>(addr); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return def; }
    }

    inline uintptr_t RawReadPtr(uintptr_t addr, uintptr_t def = 0) {
        if (!addr) return def;
        if (!IsReadablePtr(addr)) return def;
        __try { return *reinterpret_cast<uintptr_t*>(addr); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return def; }
    }

    inline bool RawReadString(uintptr_t addr, char* out, size_t outSize) {
        if (!out || outSize == 0) return false;
        out[0] = '\0';
        if (!addr) return false;
        __try {
            const char* src = reinterpret_cast<const char*>(addr);
            size_t i = 0;
            for (; i < outSize - 1 && src[i] != '\0'; ++i) out[i] = src[i];
            out[i] = '\0';
            return i > 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { out[0] = '\0'; return false; }
    }

} // namespace Memory