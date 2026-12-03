#pragma once
namespace Menu {
    namespace KeybindHUD {
        enum class ShowMode { ActiveOnly = 0, AllBinds = 1, PressedNow = 2 };

        void Update(float dt);
        void Render();
        void DrawDTIndicator(); // отдельный вызов, если нужен круг DT

        extern bool  enabled;
        extern int   showMode;      // ShowMode
        extern float posX, posY;
        extern float scale;
        extern bool  showGlow;
        extern bool  showTime;
        extern bool  showIcons;
        extern float accentR, accentG, accentB; // кастомный акцент, 0..1
        extern bool  useMenuAccent;             // true = брать из Menu::UI::accent
    }
}