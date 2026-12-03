#pragma once
#include <string>

namespace PanoramaUI {
    bool Init();
    void Shutdown();
    void Run();                 // вызывать из Present

    // Scoreboard logo
    void SetScoreboardLogo(const char* path, int sizePx = 24);
    void EnableScoreboardLogo(bool on);

    // Main menu promo
    void HideDefaultPromo(bool hide);
    void SetCustomPromoText(const char* title, const char* body);

    bool IsReady();
}