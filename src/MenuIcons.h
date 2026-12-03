// MenuIcons.h — Kroshik v3 · Fonts + SVG icons
#pragma once
#include "imgui/imgui.h"

namespace Menu {
    namespace Icons {

        // Загрузка шрифтов Inter
        void LoadFonts(ImGuiIO& io);

        // Загрузка всех SVG иконок в кэш (один раз при старте)
        void LoadIcons();

        // Шрифты (только Inter)
        ImFont* Body();
        ImFont* Medium();
        ImFont* SemiBold();
        ImFont* Small();
        ImFont* Header();
        ImFont* Title();

        // ★ Иконки через SVG
        // Возвращает текстуру или nullptr
        ImTextureID Icon(const char* name);

        // ★ Рисует иконку по позиции (левый верхний угол)
        // name = "eye", "crosshair", "settings-2" (без .svg)
        // size = размер в пикселях
        void IconDraw(const char* name,
            float x, float y, float size,
            ImU32 tint = IM_COL32(255, 255, 255, 255));

        // То же — но центрирует иконку в точке (cx, cy)
        void IconDrawCenter(const char* name,
            float cx, float cy, float size,
            ImU32 tint = IM_COL32(255, 255, 255, 255));

        bool IsLoaded();

    } // namespace Icons
} // namespace Menu