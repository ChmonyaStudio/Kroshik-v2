#pragma once
#include <Windows.h>
#include <cstdint>
#include <initializer_list>

// =====================================================================
//  Address — обёртка над чтением памяти с цепочкой оффсетов
//
//  Пример:
//      int hp = Address::ReadInternalMem<int>(pawn, { 0x34C });
//      // эквивалент: *(int*)(pawn + 0x34C)
//
//      uintptr_t boneArray = Address::ReadInternalMem<uintptr_t>(
//          pawn, { 0x330, 0x140, 0x1F0 });
//      // эквивалент: *(uintptr_t*)(*(uintptr_t*)(*(uintptr_t*)(pawn+0x330)+0x140)+0x1F0)
//
//  Каждый оффсет кроме ПОСЛЕДНЕГО разыменовывается как uintptr_t.
//  Последний используется как смещение к финальному значению типа T.
// =====================================================================
namespace Address {

    // База client.dll
    inline uintptr_t GetClientBase() {
        return reinterpret_cast<uintptr_t>(GetModuleHandleA("client.dll"));
    }

    // База engine2.dll
    inline uintptr_t GetEngineBase() {
        return reinterpret_cast<uintptr_t>(GetModuleHandleA("engine2.dll"));
    }

    // =====================================================================
    //  ReadInternalMem<T>(base, { off1, off2, ..., offN })
    // =====================================================================
    template<typename T>
    inline T ReadInternalMem(uintptr_t base, std::initializer_list<uintptr_t> offsets)
    {
        uintptr_t addr = base;

        // Идём по всем оффсетам кроме последнего — каждый разыменовываем
        size_t count = offsets.size();
        size_t i = 0;
        for (auto off : offsets) {
            i++;
            if (i == count) {
                // Последний оффсет — читаем значение типа T
                __try {
                    return *reinterpret_cast<T*>(addr + off);
                }
                __except (EXCEPTION_EXECUTE_HANDLER) {
                    return T{};
                }
            }
            else {
                // Промежуточный — разыменовываем как uintptr_t
                __try {
                    addr = *reinterpret_cast<uintptr_t*>(addr + off);
                }
                __except (EXCEPTION_EXECUTE_HANDLER) {
                    return T{};
                }
                if (!addr) return T{};
            }
        }
        return T{};
    }

    // =====================================================================
    //  SafeRead<T>(addr) — просто прочитать значение по адресу с SEH
    // =====================================================================
    template<typename T>
    inline T SafeRead(uintptr_t addr) {
        __try {
            return *reinterpret_cast<T*>(addr);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return T{};
        }
    }

    // =====================================================================
    //  SafeWrite<T>(addr, value)
    // =====================================================================
    template<typename T>
    inline bool SafeWrite(uintptr_t addr, const T& value) {
        __try {
            *reinterpret_cast<T*>(addr) = value;
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

} // namespace Address