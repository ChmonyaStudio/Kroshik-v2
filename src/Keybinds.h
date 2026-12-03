// Keybinds.h — Kroshik v2 AURORA
#pragma once
#include <string>
#include <vector>

namespace Keybinds {

enum class Mode : int {
    Hold = 0,
    Toggle,
    Always,
    Off
};

const char* ModeName(Mode m);

struct Keybind {
    std::string id;
    std::string label;
    std::string category;

    int   key  = 0;
    Mode  mode = Mode::Hold;

    // Runtime
    bool  active  = false;
    bool  pressed = false;
    bool  toggled = false;

    // Анимация HUD: 0..1 — текущая видимость
    float pulse = 0.f;
    float lastActive = -1e9f;   // время последнего активного кадра
};

Keybind* Register(const std::string& id,
                  const std::string& label,
                  const std::string& category,
                  int defaultKey = 0,
                  Mode defaultMode = Mode::Hold);

Keybind* Get(const std::string& id);
bool     Active(const std::string& id);
void     Update(float dt);          // ← теперь с dt
void     RenderHUD();
const std::vector<Keybind>& All();
void     Clear();

std::string Serialize();
void        Deserialize(const std::string& json);

std::string KeyName(int vk);

struct HUDSettings {
    bool  enabled    = true;
    float posX       = 20.f;
    float posY       = 200.f;
    float scale      = 1.0f;
    bool  showLabel  = true;
    bool  showMode   = true;
    bool  showHeader = true;
    bool  showIcon   = true;
    float fadeSpeed  = 12.f;   // скорость fade in/out
    float holdTime   = 0.35f;  // сколько держать после отпускания
    float slidePx    = 30.f;   // сдвиг при появлении
};

extern HUDSettings g_hud;

} // namespace Keybinds