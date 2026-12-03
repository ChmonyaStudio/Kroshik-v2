// Chams.h
#pragma once
#include <cstdint>

namespace Chams {
    void Init();            // создать материалы + установить хук DrawObject
    void Shutdown();        // снять хук, освободить материалы
    void Render();          // (не используется — вся работа в хуке)
    bool IsReady();
}