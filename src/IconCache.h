// IconCache.h
#pragma once

#include "imgui/imgui.h"

namespace IconCache {

    // Основная функция: получить текстуру иконки по имени (без расширения)
    //   name = "ak47"      → ищет ak47.png / ak47.svg
    //   name = "t_logo"    → ищет t_logo.png / t_logo.svg
    //   name = "helmet"    → ищет helmet.png / helmet.svg
    //
    // Возвращает ImTextureID (0 при неудаче).
    // Кэшируется внутри — повторный вызов мгновенный.
    ImTextureID Get(const char* name, int size);

    // Предзагрузка (просто вызывает Get)
    void Preload(const char* name, int size);

    // Предзагрузка массива
    void PreloadAll(const char* const* names, int count, int size);

    // Освобождение всех ресурсов
    void Shutdown();

} // namespace IconCache