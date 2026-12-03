// Trace.cpp — v5 (self-contained, без внешних GetTraceFilter)
#include "Trace.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Memory.h"
#include <Windows.h>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstring>

extern void Log(const char* text);

namespace Trace {

    static void L(const char* fmt, ...) {
        char buf[512];
        va_list ap; va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        Log(buf);
    }

    // ═══════════════════════════════════════════════════════════════
    //  MEMORY - use cached regions from Memory.h
    // ══════════════════════════════════════════════════════════════
    using Memory::IsUserPtr;
    using Memory::IsReadablePtr;
    using Memory::RawRead;
    using Memory::RawReadPtr;

    static inline bool IsHeapPtr(uintptr_t p) {
        return p > 0x10000 && p < 0x7FFFFFFFFFFFULL;
    }

    // ════════════════════════════════════════════════════════════════
    //  PATTERN
    // ═══════════════════════════════════════════════════════════════
    struct PatternCache {
        uint8_t bytes[256] = {};
        uint8_t mask[256] = {};
        int     count = 0;
        bool    valid = false;
    };

    static PatternCache ParsePattern(const char* pattern) {
        PatternCache pc;
        if (!pattern) return pc;
        auto hex = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            return -1;
            };
        const char* p = pattern;
        while (*p && pc.count < 256) {
            while (*p == ' ') p++;
            if (!*p) break;
            if (*p == '?') {
                pc.bytes[pc.count] = 0; pc.mask[pc.count] = 0; pc.count++;
                p++; if (*p == '?') p++;
            }
            else {
                int hi = hex(p[0]), lo = hex(p[1]);
                if (hi < 0 || lo < 0) break;
                pc.bytes[pc.count] = (uint8_t)((hi << 4) | lo);
                pc.mask[pc.count] = 1; pc.count++;
                p += 2;
            }
        }
        pc.valid = (pc.count >= 4);
        return pc;
    }

    static int FindPatternAll(HMODULE hMod, const char* pattern,
        uintptr_t* out, int maxOut)
    {
        if (!hMod || !pattern || !out || maxOut <= 0) return 0;
        PatternCache pc = ParsePattern(pattern);
        if (!pc.valid) return 0;
        uint8_t* base = (uint8_t*)hMod;
        auto* dos = (IMAGE_DOS_HEADER*)base;
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
        auto* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
        int found = 0;
        auto* section = IMAGE_FIRST_SECTION(nt);
        for (WORD i = 0; i < nt->FileHeader.NumberOfSections && found < maxOut; ++i, ++section) {
            if (!(section->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
            uint8_t* start = base + section->VirtualAddress;
            size_t size = section->Misc.VirtualSize;
            if (size < (size_t)pc.count) continue;
            for (size_t j = 0; j + pc.count <= size && found < maxOut; ++j) {
                bool match = true;
                for (int k = 0; k < pc.count; ++k) {
                    if (pc.mask[k] && start[j + k] != pc.bytes[k]) { match = false; break; }
                }
                if (match) out[found++] = (uintptr_t)(start + j);
            }
        }
        return found;
    }

    // ═══════════════════════════════════════════════════════════════
    //  STRUCTS
    // ═══════════════════════════════════════════════════════════════
    struct Vec3 { float x, y, z; };

    struct ray_t {
        Vec3    m_vStart;      // 0x00
        Vec3    m_vEnd;        // 0x0C
        Vec3    m_vMins;       // 0x18
        Vec3    m_vMaxs;       // 0x24
        uint8_t pad_001[0x4];  // 0x30
        uint8_t type;          // 0x34
        uint8_t pad_002[0x0B]; // 0x35..0x40
    };
    static_assert(sizeof(ray_t) == 0x40);

    struct trace_filter_t {
        void* vtable;          // 0x00
        uint64_t trace_mask;      // 0x08
        uint8_t  pad_002[0x80];   // 0x10..0x90
    };

    struct game_trace_t {
        void* Surface;       // 0x00
        uintptr_t   HitEntity;     // 0x08
        void* HitboxData;    // 0x10
        uint8_t     pad_001[0x38]; // 0x18..0x50
        uint32_t    Contents;      // 0x50
        uint8_t     pad_002[0x6C]; // 0x54..0xC0
        Vec3        m_start_pos;   // 0xC0
        Vec3        m_end_pos;     // 0xCC
        Vec3        m_normal;      // 0xD8
        Vec3        m_pos;         // 0xE4
        uint8_t     pad_003[0x4];  // 0xF0
        float       Fraction;      // 0xF4
        uint8_t     pad_004[0x3C]; // 0xF8..0x134
    };
    static_assert(sizeof(game_trace_t) >= 0x134);

    // ═══════════════════════════════════════════════════════════════
    //  FILTER — самодостаточная реализация
    // ═══════════════════════════════════════════════════════════════
    //  Проблема: CTraceFilter в CS2 — виртуальный класс. Если передать
    //  объект с нулевой vtable → AV внутри TraceShape, когда движок
    //  вызовет filter->ShouldHitEntity(...).
    //
    //  Решение: своя vtable из двух функций-заглушек:
    //    [0] dtor              — no-op
    //    [1] ShouldHitEntity   — всегда true
    //  Такая vtable живёт в .rdata и валидна всегда. Это работает,
    //  если движок вызывает только эти два метода (а он вызывает
    //  в основном их + GetCollisionGroup).
    //
    //  ВАЖНО: layout vtable в Source 2:
    //    0x00 — dtor (scalar deleting)
    //    0x08 — ShouldHitEntity
    //    0x10 — GetCollisionGroup (в некоторых билдах)
    // ═══════════════════════════════════════════════════════════════

    // Сигнатуры функций для vtable
    using fn_shouldhit = bool(__fastcall*)(void*, void*);
    using fn_getcoll = int(__fastcall*)(void*);

    static bool __fastcall ShouldHitEntityStub(void*, void*) {
        return true;    // не игнорируем никого
    }
    static int  __fastcall GetCollisionGroupStub(void*) {
        return 0;       // COLLISION_GROUP_DEFAULT
    }
    static void __fastcall DtorStub(void*) {}

    struct FakeFilterVtable {
        void* dtor;                // 0x00
        void* shouldHitEntity;     // 0x08
        void* getCollisionGroup;   // 0x10
    };

    static FakeFilterVtable s_fakeVtable = {
        (void*)&DtorStub,
        (void*)&ShouldHitEntityStub,
        (void*)&GetCollisionGroupStub,
    };

    // Сам фильтр: vtable + trace_mask + запас
    alignas(16) static trace_filter_t s_filter = {};

    // Инициализация фильтра (один раз)
    static void EnsureFilterInit() {
        static bool inited = false;
        if (inited) return;
        inited = true;
        s_filter.vtable = &s_fakeVtable;
        s_filter.trace_mask = 0x1C1003;   // MASK_SHOT|MASK_VISIBLE
        L("[Trace] fake filter initialized (vtable=0x%llX mask=0x%llX)",
            (unsigned long long)(uintptr_t)s_filter.vtable,
            (unsigned long long)s_filter.trace_mask);
    }

    static trace_filter_t* GetTraceFilter() {
        EnsureFilterInit();
        return &s_filter;
    }

    // ═══════════════════════════════════════════════════════════════
    //  CANDIDATES
    // ═══════════════════════════════════════════════════════════════
    using fnTraceShape = bool(__fastcall*)(void*, ray_t&, Vec3*, Vec3*,
        trace_filter_t&, game_trace_t&);

    struct Candidate {
        void* i_trace;
        uintptr_t    i_trace_addr;
        fnTraceShape fn;
        uintptr_t    fn_addr;
        const char* name;
    };

    static Candidate s_candidates[32];
    static int       s_candidateCount = 0;
    static int       s_activeCandidate = -1;

    static ULONGLONG s_lastInitAttempt = 0;
    static const ULONGLONG kRetryIntervalMs = 3000;

    // ═══════════════════════════════════════════════════════════════
    //  COLLECT i_trace
    // ═══════════════════════════════════════════════════════════════
    static void CollectITraceCandidates(HMODULE hClient) {
        struct Pat {
            const char* pat;
            int         mode;   // 0 = *(globalAddr), 1 = globalAddr
        } pats[] = {
            { "48 8B 0D ? ? ? ? 4C 8B C0",  0 },
            { "48 8B 0D ? ? ? ? 48 8B D8",  0 },
            { "48 8B 0D ? ? ? ? 48 8B F0",  0 },
            { "48 8B 0D ? ? ? ? 48 8B F9",  0 },
            { "48 8B 0D ? ? ? ? E8",        0 },
            { "48 8B 05 ? ? ? ? 48 8B 0D",  0 },
            { "48 8D 0D ? ? ? ? E8",        1 },
        };

        uintptr_t matches[16];
        for (auto& p : pats) {
            int n = FindPatternAll(hClient, p.pat, matches, 16);
            for (int i = 0; i < n && s_candidateCount < 32; ++i) {
                __try {
                    int32_t rel = *(int32_t*)(matches[i] + 3);
                    uintptr_t globalAddr = matches[i] + 7 + rel;
                    void* val = p.mode == 0 ? *(void**)globalAddr
                        : (void*)globalAddr;
                    if (!IsHeapPtr((uintptr_t)val)) continue;

                    void* vt = *(void**)val;
                    if (!IsReadablePtr((uintptr_t)vt)) continue;

                    bool dup = false;
                    for (int k = 0; k < s_candidateCount; ++k)
                        if (s_candidates[k].i_trace == val) { dup = true; break; }
                    if (dup) continue;

                    auto& c = s_candidates[s_candidateCount++];
                    c.i_trace = val;
                    c.i_trace_addr = globalAddr;
                    c.fn = nullptr;
                    c.fn_addr = 0;
                    c.name = "i_trace";
                }
                __except (EXCEPTION_EXECUTE_HANDLER) {}
            }
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  COLLECT TraceShape
    // ═══════════════════════════════════════════════════════════════
    static void CollectTraceShapeCandidates(HMODULE hClient) {
        uintptr_t matches[16];

        const char* prologSig =
            "48 89 5C 24 10 48 89 74 24 18 48 89 7C 24 20 48 89 4C 24 08 55 41 54 41 55 41 56 41 57 48 8D";
        int n = FindPatternAll(hClient, prologSig, matches, 16);
        for (int i = 0; i < n && s_candidateCount < 32; ++i) {
            auto& c = s_candidates[s_candidateCount++];
            c.i_trace = nullptr;
            c.i_trace_addr = 0;
            c.fn = (fnTraceShape)matches[i];
            c.fn_addr = matches[i];
            c.name = "TraceShape(prolog)";
        }

        const char* prologSigShort = "48 89 5C 24 10 48 89 74 24 18 48 89 7C 24 20";
        n = FindPatternAll(hClient, prologSigShort, matches, 16);
        for (int i = 0; i < n && s_candidateCount < 32; ++i) {
            bool dup = false;
            for (int k = 0; k < s_candidateCount; ++k)
                if (s_candidates[k].fn_addr == matches[i]) { dup = true; break; }
            if (dup) continue;
            auto& c = s_candidates[s_candidateCount++];
            c.i_trace = nullptr;
            c.i_trace_addr = 0;
            c.fn = (fnTraceShape)matches[i];
            c.fn_addr = matches[i];
            c.name = "TraceShape(short)";
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  TEST
    // ═══════════════════════════════════════════════════════════════
    static bool TestCandidate(Candidate& c) {
        if (!c.fn || !c.i_trace) return false;

        trace_filter_t* filter = GetTraceFilter();
        if (!filter) return false;

        ray_t ray = {};
        ray.m_vStart = { 0.f, 0.f, 64.f };
        ray.m_vEnd = { 10000.f, 0.f, 64.f };
        ray.m_vMins = { 0.f, 0.f, 0.f };
        ray.m_vMaxs = { 0.f, 0.f, 0.f };
        ray.type = 0;

        game_trace_t trace = {};

        __try {
            c.fn(c.i_trace, ray, &ray.m_vStart, &ray.m_vEnd, *filter, trace);

            bool wroteEnd =
                trace.m_end_pos.x != ray.m_vEnd.x ||
                trace.m_end_pos.y != ray.m_vEnd.y ||
                trace.m_end_pos.z != ray.m_vEnd.z;
            bool wroteNormal =
                trace.m_normal.x != 0.f ||
                trace.m_normal.y != 0.f ||
                trace.m_normal.z != 0.f;

            if (wroteEnd || wroteNormal) {
                L("[Trace] candidate '%s' fn=0x%llX i_trace=0x%llX OK (endChanged=%d normalSet=%d frac=%.3f)",
                    c.name,
                    (unsigned long long)c.fn_addr,
                    (unsigned long long)(uintptr_t)c.i_trace,
                    wroteEnd, wroteNormal, trace.Fraction);
                return true;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}

        return false;
    }

    // ═══════════════════════════════════════════════════════════════
    //  INIT
    // ═══════════════════════════════════════════════════════════════
    bool Init() {
        if (s_activeCandidate >= 0) return true;

        ULONGLONG now = GetTickCount64();
        if (now - s_lastInitAttempt < kRetryIntervalMs) return false;
        s_lastInitAttempt = now;

        HMODULE hClient = GetModuleHandleA("client.dll");
        if (!hClient) { L("[Trace] no client.dll"); return false; }

        EnsureFilterInit();

        s_candidateCount = 0;
        CollectITraceCandidates(hClient);
        CollectTraceShapeCandidates(hClient);

        L("[Trace] collected %d candidates (retry in %llu ms on fail)",
            s_candidateCount, (unsigned long long)kRetryIntervalMs);

        int tested = 0;
        for (int it = 0; it < s_candidateCount; ++it) {
            if (!s_candidates[it].i_trace) continue;
            for (int fs = 0; fs < s_candidateCount; ++fs) {
                if (!s_candidates[fs].fn) continue;
                if (tested++ > 64) break;

                Candidate c;
                c.i_trace = s_candidates[it].i_trace;
                c.i_trace_addr = s_candidates[it].i_trace_addr;
                c.fn = s_candidates[fs].fn;
                c.fn_addr = s_candidates[fs].fn_addr;
                c.name = "combo";

                if (TestCandidate(c)) {
                    s_activeCandidate = it;
                    s_candidates[it].fn = c.fn;
                    s_candidates[it].fn_addr = c.fn_addr;
                    s_candidates[it].name = "OK";
                    L("[Trace] ACTIVE: i_trace=0x%llX TraceShape=0x%llX",
                        (unsigned long long)(uintptr_t)c.i_trace,
                        (unsigned long long)c.fn_addr);
                    return true;
                }
            }
        }

        L("[Trace] Init FAILED — no working candidate");
        s_activeCandidate = -1;
        return false;
    }

    int GetActiveCandidate() { return s_activeCandidate; }
    const char* GetActiveCandidateName() {
        if (s_activeCandidate < 0) return "none";
        return s_candidates[s_activeCandidate].name;
    }
    int GetCandidateCount() { return s_candidateCount; }

    // ═══════════════════════════════════════════════════════════════
    //  RAYCAST
    // ═══════════════════════════════════════════════════════════════
    Result Raycast(const Vector3& start, const Vector3& end, uintptr_t /*skipPawn*/) {
        Result r;
        r.fraction = 1.f;
        if (s_activeCandidate < 0) return r;

        Candidate& c = s_candidates[s_activeCandidate];
        if (!c.fn || !c.i_trace) return r;

        trace_filter_t* filter = GetTraceFilter();
        if (!filter) return r;

        ray_t ray = {};
        ray.m_vStart = { start.x, start.y, start.z };
        ray.m_vEnd = { end.x,   end.y,   end.z };
        ray.m_vMins = { 0.f, 0.f, 0.f };
        ray.m_vMaxs = { 0.f, 0.f, 0.f };
        ray.type = 0;

        game_trace_t trace = {};

        __try {
            bool ok = c.fn(c.i_trace, ray,
                &ray.m_vStart, &ray.m_vEnd,
                *filter, trace);
            if (ok) {
                float frac = trace.Fraction;
                if (frac < 0.f || frac > 1.f) frac = 1.f;
                r.fraction = frac;
                r.hit = (frac < 0.97f);
                r.entity = trace.HitEntity;

                if (IsReadablePtr((uintptr_t)trace.Surface)) {
                    __try {
                        float pen = *(float*)((uintptr_t)trace.Surface + 0x08);
                        int   mat = *(int*)((uintptr_t)trace.Surface + 0x14);
                        r.material = mat;
                        r.penetrable = (pen >= 2.0f) || (mat == 'W') || (mat == 'w');
                    }
                    __except (EXCEPTION_EXECUTE_HANDLER) {}
                }
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            L("[Trace] EXCEPTION in TraceShape — candidate disabled");
            s_activeCandidate = -1;
            r.fraction = 1.f;
        }

        return r;
    }

    bool IsVisible(const Vector3& start, const Vector3& end,
        uintptr_t skipPawn, uintptr_t enemyPawn)
    {
        Result r = Raycast(start, end, skipPawn);
        if (r.fraction >= 0.97f) return true;
        if (enemyPawn && r.entity == enemyPawn) return true;
        if (r.penetrable) return true;
        return false;
    }

    bool CanPenetrate(const Vector3& start, const Vector3& end,
        uintptr_t skipPawn)
    {
        Result r = Raycast(start, end, skipPawn);
        if (r.fraction >= 0.97f) return true;
        return r.penetrable;
    }

} // namespace Trace