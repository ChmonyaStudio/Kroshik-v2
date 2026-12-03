// MenuChangelog.h — Kroshik v4 · Changelog with tags
#pragma once
#include <string>
#include <vector>
#include "imgui/imgui.h"

namespace Menu {
    namespace Changelog {

        struct Change {
            std::string type;   // "feat" / "fix" / "tweak" / "remove"
            std::string text;
        };

        // ★ Метаданные тега (из JSON)
        struct TagMeta {
            std::string label;      // "NEW", "BETA", ...
            ImU32       color;      // 0xAABBGGRR
            std::string icon;       // "sparkles"
            bool        valid = false;
        };

        struct Entry {
            std::string version;
            std::string date;
            std::string title;
            std::string tag;        // "new" / "beta" / "major" / ...
            std::vector<Change> changes;

            // runtime (заполняется при загрузке)
            TagMeta meta;
        };

        void Load();
        const std::vector<Entry>& Entries();

        // Найти метаданные тега (для рендера)
        const TagMeta* GetTagMeta(const std::string& tag);

    } // namespace Changelog
} // namespace Menu