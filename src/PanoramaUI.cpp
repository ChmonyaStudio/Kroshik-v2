// PanoramaUI.cpp — real implementation (vtable calls + RunScript)
#include "PanoramaUI.h"
#include <Windows.h>
#include <string>
#include <cstdio>
#include <cstdarg>

extern void Log(const char* text);

namespace PanoramaUI {

    static bool s_ready = false;
    static bool s_logoOn = false;
    static bool s_hidePromo = false;
    static std::string s_logoPath;
    static int s_logoSize = 24;
    static std::string s_promoTitle;
    static std::string s_promoBody;

    static void* s_engine = nullptr;
    static void* s_client = nullptr;

    static void L(const char* fmt, ...) {
        char buf[512];
        va_list ap; va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        Log(buf);
    }

    using CreateInterfaceFn = void* (*)(const char*, int*);

    static void* GetIface(const char* mod, const char* name) {
        HMODULE h = GetModuleHandleA(mod);
        if (!h) return nullptr;
        auto fn = (CreateInterfaceFn)GetProcAddress(h, "CreateInterface");
        if (!fn) return nullptr;
        int r = 0;
        void* p = nullptr;
        __try { p = fn(name, &r); }
        __except (EXCEPTION_EXECUTE_HANDLER) { p = nullptr; }
        return p;
    }

    // ★ VTable-вызовы
    // В CS2 PanoramaUIEngine001 VTable:
    // vt[0] = destructor
    // vt[1] = RunScript
    // vt[2] = ...
    // (нужно проверить через отладчик, но обычно RunScript на vt[1])

    using RunScriptFn = void(__fastcall*)(void* thisptr, const char* script);
    static RunScriptFn s_RunScript = nullptr;

    // ★ JavaScript-код для изменения UI
    static std::string BuildLogoScript() {
        if (s_logoPath.empty()) return "";
        char script[1024];
        snprintf(script, sizeof(script),
            "$('#MainMenuLogo').css('background-image', 'url(\"%s\")');"
            "$('#MainMenuLogo').css('background-size', 'contain');"
            "$('#MainMenuLogo').css('width', '%dpx');"
            "$('#MainMenuLogo').css('height', '%dpx');",
            s_logoPath.c_str(), s_logoSize, s_logoSize);
        return script;
    }

    static std::string BuildHidePromoScript() {
        return "$('#ArsenalTab').hide();"
            "$('#StoreTab').hide();"
            "$('#NewsTab').hide();"
            "$('#PrimeTab').hide();";
    }

    static std::string BuildPromoTextScript() {
        if (s_promoTitle.empty() && s_promoBody.empty()) return "";
        char script[1024];
        snprintf(script, sizeof(script),
            "$('#CustomPromoTitle').text('%s');"
            "$('#CustomPromoBody').text('%s');",
            s_promoTitle.c_str(), s_promoBody.c_str());
        return script;
    }

    static void RunJS(const std::string& js) {
        if (!s_engine || js.empty()) return;
        if (!s_RunScript) {
            // ★ Если VTable не инициализирован, пробуем найти
            void** vt = *(void***)s_engine;
            if (vt && vt[1]) {
                s_RunScript = (RunScriptFn)vt[1];
            }
        }
        if (s_RunScript) {
            __try {
                s_RunScript(s_engine, js.c_str());
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                L("[PanoramaUI] RunScript EXCEPTION");
            }
        }
    }

    bool Init() {
        s_engine = GetIface("panorama.dll", "PanoramaUIEngine001");
        s_client = GetIface("panoramauiclient.dll", "PanoramaUIClient001");

        L("[PanoramaUI] engine=%p client=%p", s_engine, s_client);

        if (!s_engine) {
            L("[PanoramaUI] engine not found (ok, feature disabled)");
            s_ready = false;
            return false;
        }

        // ★ Всегда включено
        s_logoOn = true;
        s_hidePromo = true;
        s_logoPath = "C:/kroshikv2/assets/icons/logo.ico";
        s_logoSize = 32;
        s_promoTitle = "KROSHIK V2";
        s_promoBody = "Welcome to the game!";

        // ★ Инициализируем VTable (RunScript)
        void** vt = *(void***)s_engine;
        if (vt) {
            // Пробуем разные индексы, пока не найдём рабочий RunScript
            for (int i = 1; i < 20; i++) {
                if (vt[i]) {
                    s_RunScript = (RunScriptFn)vt[i];
                    L("[PanoramaUI] Trying vt[%d] = %p", i, s_RunScript);
                    // Тестовый вызов (если упадёт — поймаем SEH)
                    __try {
                        s_RunScript(s_engine, "console.log('Kroshik test');");
                        L("[PanoramaUI] vt[%d] WORKED!", i);
                        break;
                    }
                    __except (EXCEPTION_EXECUTE_HANDLER) {
                        L("[PanoramaUI] vt[%d] EXCEPTION, trying next", i);
                        s_RunScript = nullptr;
                    }
                }
            }
        }

        if (!s_RunScript) {
            L("[PanoramaUI] RunScript not found, feature disabled");
            s_ready = false;
            return false;
        }

        s_ready = true;
        L("[PanoramaUI] ready (auto mode)");
        return true;
    }

    void Shutdown() {
        s_ready = false;
        s_engine = nullptr;
        s_client = nullptr;
        s_RunScript = nullptr;
    }

    bool IsReady() { return s_ready; }

    void SetScoreboardLogo(const char* path, int sizePx) {
        s_logoPath = path ? path : "";
        s_logoSize = sizePx > 0 ? sizePx : 24;
    }

    void EnableScoreboardLogo(bool on) { s_logoOn = on; }
    void HideDefaultPromo(bool hide) { s_hidePromo = hide; }

    void SetCustomPromoText(const char* title, const char* body) {
        s_promoTitle = title ? title : "";
        s_promoBody = body ? body : "";
    }

    void Run() {
        if (!s_ready || !s_RunScript) return;

        // ★ Всегда применяем
        static bool s_applied = false;
        if (!s_applied) {
            s_applied = true;

            // 1. Логотип
            RunJS(BuildLogoScript());

            // 2. Скрытие промо
            RunJS(BuildHidePromoScript());

            // 3. Кастомный текст
            RunJS(BuildPromoTextScript());

            L("[PanoramaUI] Applied logo + hide promo");
        }
    }
}