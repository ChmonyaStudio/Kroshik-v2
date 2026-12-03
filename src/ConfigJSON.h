// ConfigJSON.h — Kroshik v3 · JSON config
#pragma once
#include <string>
#include <vector>

namespace Menu {
namespace ConfigJSON {

struct Settings {
    bool  autoSaveOnExit   = true;
    bool  autoSaveOnChange = false;
    bool  loadOnStartup    = true;
    float autoSaveDelay    = 3.0f;
};
extern Settings g_settings;

void Init();
void SaveCurrent();
void LoadCurrent();

bool SaveAs(const std::string& name);
bool Load(const std::string& name);
bool Delete(const std::string& name);
bool Exists(const std::string& name);

std::vector<std::string> ListProfiles();

const std::string& CurrentProfile();
void SetCurrentProfile(const std::string& name);

bool ExportToClipboard();
bool ImportFromClipboard();

void TickAutoSave(float dt);
void OnExit();

} // namespace ConfigJSON
} // namespace Menu