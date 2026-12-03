// Trace.h
#pragma once
#include "Vector.h"
#include <cstdint>

namespace Trace {

    bool Init();

    struct Result {
        bool      hit = false;
        float     fraction = 1.f;
        uintptr_t entity = 0;
        int       material = 0;
        bool      penetrable = false;
    };

    Result Raycast(const Vector3& start, const Vector3& end, uintptr_t skipPawn);

    bool IsVisible(const Vector3& start, const Vector3& end,
        uintptr_t skipPawn, uintptr_t enemyPawn);

    bool CanPenetrate(const Vector3& start, const Vector3& end,
        uintptr_t skipPawn);

    // ─── диагностика ───
    // какой кандидат сработал (для лога/меню)
    int   GetActiveCandidate();
    const char* GetActiveCandidateName();
    int   GetCandidateCount();
}