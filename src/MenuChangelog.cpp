// MenuChangelog.cpp — Kroshik v4
#include "MenuChangelog.h"
#include "Assets.h"
#include "MenuAnim.h"
#include "../nlohmann/json.hpp"
#include <fstream>
#include <unordered_map>
#include <cstdio>

extern void Log(const char* text);

namespace Menu {
    namespace Changelog {

        using json = nlohmann::json;

        static std::vector<Entry> s_entries;
        static std::unordered_map<std::string, TagMeta> s_tagMeta;
        static bool s_loaded = false;

        // ── hex "#RRGGBB" → ImU32 (ABGR)
        static ImU32 HexToU32(const std::string& hex) {
            if (hex.size() < 7 || hex[0] != '#') return IM_COL32(255, 255, 255, 255);
            auto hx = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return 0;
                };
            int r = hx(hex[1]) * 16 + hx(hex[2]);
            int g = hx(hex[3]) * 16 + hx(hex[4]);
            int b = hx(hex[5]) * 16 + hx(hex[6]);
            return IM_COL32(r, g, b, 255);
        }

        void Load() {
            if (s_loaded) return;
            s_loaded = true;
            s_entries.clear();
            s_tagMeta.clear();

            std::string path = Assets::Path("changelog.json");
            std::ifstream f(path);
            if (!f.is_open()) {
                Log("[Changelog] Not found");
                return;
            }

            try {
                json j;
                f >> j;

                // ── читаем метаданные тегов
                if (j.contains("tagMeta") && j["tagMeta"].is_object()) {
                    for (auto& [key, val] : j["tagMeta"].items()) {
                        TagMeta tm;
                        tm.label = val.value("label", key);
                        tm.color = HexToU32(val.value("color", "#FFFFFF"));
                        tm.icon = val.value("icon", "circle");
                        tm.valid = true;
                        s_tagMeta[key] = tm;
                    }
                }

                // ── читаем записи
                if (j.contains("entries") && j["entries"].is_array()) {
                    for (auto& e : j["entries"]) {
                        Entry en;
                        en.version = e.value("version", "?");
                        en.date = e.value("date", "?");
                        en.title = e.value("title", "");
                        en.tag = e.value("tag", "");

                        // резолвим метаданные тега
                        if (!en.tag.empty()) {
                            auto it = s_tagMeta.find(en.tag);
                            if (it != s_tagMeta.end())
                                en.meta = it->second;
                        }

                        if (e.contains("changes") && e["changes"].is_array()) {
                            for (auto& c : e["changes"]) {
                                Change ch;
                                ch.type = c.value("type", "tweak");
                                ch.text = c.value("text", "");
                                if (!ch.text.empty())
                                    en.changes.push_back(ch);
                            }
                        }
                        s_entries.push_back(en);
                    }
                }

                char buf[160];
                snprintf(buf, sizeof(buf),
                    "[Changelog] Loaded %zu entries, %zu tags",
                    s_entries.size(), s_tagMeta.size());
                Log(buf);
            }
            catch (const std::exception& e) {
                char buf[512];
                snprintf(buf, sizeof(buf), "[Changelog] Parse error: %s", e.what());
                Log(buf);
            }
        }

        const std::vector<Entry>& Entries() { return s_entries; }

        const TagMeta* GetTagMeta(const std::string& tag) {
            auto it = s_tagMeta.find(tag);
            if (it == s_tagMeta.end()) return nullptr;
            return &it->second;
        }

    } // namespace Changelog
} // namespace Menu