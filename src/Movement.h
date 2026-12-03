// Movement.h
#pragma once
#include <cstdint>

namespace Movement {
    void Init();
    void OnCreateMove(void* pCmd);   // Вызывать из hkCreateMove ПОСЛЕ оригинала
    void Render();
}