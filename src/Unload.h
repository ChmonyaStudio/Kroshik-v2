#pragma once
#include <Windows.h>

namespace Unload {
    // Установить HMODULE своей DLL (обычно в DllMain)
    void SetModule(HMODULE h);
    HMODULE GetModule();

    // Коллбэк очистки — вызывается перед выгрузкой.
    // Сюда вешай: восстановление хуков, удаление WndProc,
    // остановку потоков, удаление ImGui-контекста и т.д.
    typedef void(*CleanupFn)();
    void RegisterCleanup(CleanupFn fn);

    // Основная функция — запускает фоновый поток и выгружает DLL.
    // Безопасно вызывать из UI потока.
    void Unload();

    // Утилиты (можно вызывать отдельно)
    void HideFromPEB(HMODULE hMod);
    void WipePEHeaders(HMODULE hMod);
}