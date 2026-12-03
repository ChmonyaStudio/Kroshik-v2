// Config.h — Kroshik v2 AURORA
#pragma once
#include <string>
#include <vector>

namespace Config {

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

struct Settings {
    bool  autoSaveOnExit   = true;
    bool  autoSaveOnChange = true;
    bool  loadOnStartup    = true;
    bool  hwidLockNew      = false;
    float autoSaveDelay    = 5.0f;
};
extern Settings g_settings;

void TickAutoSave(float dt);
void OnExit();

// Новая функция — узнать дату изменения профиля
std::string GetProfileTimestamp(const std::string& name);

} // namespace Config