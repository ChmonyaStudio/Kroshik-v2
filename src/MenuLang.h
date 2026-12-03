// MenuLang.h — Kroshik v3 · Локализация через JSON
#pragma once
#include <string>
#include <unordered_map>

namespace Menu {
namespace Lang {

    enum Language : int {
        LANG_EN = 0,
        LANG_RU,
        LANG_UK,
        LANG_TR,
        LANG_ZH,       // ★ ДОБАВЬ
        LANG_COUNT
    };

    void Init();
    void SetLanguage(Language lang);
    Language GetLanguage();

    // Основной API: T("key") → перевод или сам ключ если нет
    const char* T(const char* key);

    const char* GetLanguageName(Language lang);
    const char* GetLanguageCode(Language lang);
    Language    DetectSystemLanguage();

} // namespace Lang
} // namespace Menu