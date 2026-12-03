// Watermark.h — Kroshik v6 · Aurora Glass
// Public API is intentionally unchanged: Menu.cpp applies the settings every
// frame and MenuPages.h only touches the Menu::UI fields + SetEnabled().
#pragma once
#include "imgui/imgui.h"

namespace Watermark {

    void Init();
    void Update(float dt);
    void Render();

    bool IsEnabled();
    void SetEnabled(bool e);

    void SetConfigName(const char* name);
    const char* GetConfigName();

    // Settings mirror. Position / anchor / binds are read live from Menu::UI
    // inside Render(), so this signature stays source-compatible with v3.
    void ApplySettings(bool enabled,
        bool showAvatar, bool showName, bool showConfig,
        bool showTime, bool showUptime, bool showPing,
        bool showServer, bool showFps, bool showSteamId,
        bool showFeatures,
        float scale, int padding, int rounding,
        bool gradient, bool glow, bool shimmer);

} // namespace Watermark
