// Config.cpp — Kroshik v2 AURORA
#include "Config.h"
#include "Menu.h"
#include "Keybinds.h"
#include "Watermark.h"
#include "Assets.h"
#include "KroshikFormat.h"

#include <nlohmann/json.hpp>              // ★ путь как в Menu.cpp
#include <Windows.h>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <chrono>                // ★ добавлено — нужен для GetProfileTimestamp
#include <algorithm>
#include <vector>
#include <string>

namespace fs = std::filesystem;
using json = nlohmann::json;

extern void Log(const char* text);

namespace Config {

    Settings g_settings;

    // ═══════════════════════════════════════════════════════════════
    //  STATE
    // ═══════════════════════════════════════════════════════════════
    static std::string s_currentProfile = "default";
    static float       s_autoSaveTimer = 0.f;
    static std::string s_lastSerialized;

    // ═══════════════════════════════════════════════════════════════
    //  PATHS
    // ═══════════════════════════════════════════════════════════════

    // ★ Универсальный хелпер — превращает любой возврат RootDir() в fs::path
    static fs::path RootPath() {
        return fs::path(Assets::RootDir());
    }

    static fs::path ConfigsDir() {
        fs::path dir = RootPath() / "configs";   // ← теперь работает
        std::error_code ec;
        fs::create_directories(dir, ec);
        return dir;
    }

    static fs::path ProfilePath(const std::string& name) {
        return ConfigsDir() / (name + KroshikFormat::EXT);
    }

    // ═══════════════════════════════════════════════════════════════
    //  SERIALIZE
    // ═══════════════════════════════════════════════════════════════
    static json SerializeAll() {
        json j;
        j["version"] = 1;
        j["saved_at"] = (long long)time(nullptr);

        // ── UI ──
        {
            json u;
            u["fontSize"] = Menu::UI::fontSize;
            u["animationSpeed"] = Menu::UI::animationSpeed;
            u["contentFade"] = Menu::UI::contentFade;
            u["compactMode"] = Menu::UI::compactMode;
            u["accentColor"] = { Menu::UI::accentColor[0], Menu::UI::accentColor[1],
                                    Menu::UI::accentColor[2], Menu::UI::accentColor[3] };
            u["accent2Color"] = { Menu::UI::accent2Color[0], Menu::UI::accent2Color[1],
                                    Menu::UI::accent2Color[2], Menu::UI::accent2Color[3] };
            u["accent3Color"] = { Menu::UI::accent3Color[0], Menu::UI::accent3Color[1],
                                    Menu::UI::accent3Color[2], Menu::UI::accent3Color[3] };
            u["bgColor"] = { Menu::UI::bgColor[0], Menu::UI::bgColor[1],
                                    Menu::UI::bgColor[2], Menu::UI::bgColor[3] };
            u["cardColor"] = { Menu::UI::cardColor[0], Menu::UI::cardColor[1],
                                    Menu::UI::cardColor[2], Menu::UI::cardColor[3] };
            u["borderColor"] = { Menu::UI::borderColor[0], Menu::UI::borderColor[1],
                                    Menu::UI::borderColor[2], Menu::UI::borderColor[3] };
            u["wmEnabled"] = Menu::UI::wmEnabled;
            u["wmShowAvatar"] = Menu::UI::wmShowAvatar;
            u["wmShowName"] = Menu::UI::wmShowName;
            u["wmShowConfig"] = Menu::UI::wmShowConfig;
            u["wmShowTime"] = Menu::UI::wmShowTime;
            u["wmShowUptime"] = Menu::UI::wmShowUptime;
            u["wmShowPing"] = Menu::UI::wmShowPing;
            u["wmShowServer"] = Menu::UI::wmShowServer;
            u["wmShowFps"] = Menu::UI::wmShowFps;
            u["wmShowSteamId"] = Menu::UI::wmShowSteamId;
            u["wmShowFeatures"] = Menu::UI::wmShowFeatures;
            u["wmScale"] = Menu::UI::wmScale;
            u["wmPadding"] = Menu::UI::wmPadding;
            u["wmRounding"] = Menu::UI::wmRounding;
            u["wmGradient"] = Menu::UI::wmGradient;
            u["wmGlow"] = Menu::UI::wmGlow;
            u["wmShimmer"] = Menu::UI::wmShimmer;
            j["ui"] = u;
        }

        // ── ESP ──
        {
            json e;
            e["Enabled"] = Menu::ESP::Enabled;
            e["Box"] = Menu::ESP::Box;
            e["BoxStyle"] = Menu::ESP::BoxStyle;
            e["Filled"] = Menu::ESP::Filled;
            e["FillAlpha"] = Menu::ESP::FillAlpha;
            e["Health"] = Menu::ESP::Health;
            e["Name"] = Menu::ESP::Name;
            e["Weapon"] = Menu::ESP::Weapon;
            e["Skeleton"] = Menu::ESP::Skeleton;
            e["SkeletonTeam"] = Menu::ESP::SkeletonTeam;
            e["SkeletonThickness"] = Menu::ESP::SkeletonThickness;
            e["HeadDot"] = Menu::ESP::HeadDot;
            e["TeamCheck"] = Menu::ESP::TeamCheck;
            e["MaxDistance"] = Menu::ESP::MaxDistance;
            e["UnlimitedDistance"] = Menu::ESP::UnlimitedDistance;
            e["ShowStates"] = Menu::ESP::ShowStates;
            e["OffscreenIndicator"] = Menu::ESP::OffscreenIndicator;
            j["esp"] = e;
        }

        // ── Legit ──
        {
            json l;
            l["Enabled"] = Menu::Legit::Enabled;
            l["AimKey"] = Menu::Legit::AimKey;
            l["AutoFire"] = Menu::Legit::AutoFire;
            l["VisibleCheck"] = Menu::Legit::VisibleCheck;
            l["TeamCheck"] = Menu::Legit::TeamCheck;
            l["Fov"] = Menu::Legit::Fov;
            l["DrawFov"] = Menu::Legit::DrawFov;
            l["FovCircleAlpha"] = Menu::Legit::FovCircleAlpha;
            l["FovCircleThickness"] = Menu::Legit::FovCircleThickness;
            l["Smooth"] = Menu::Legit::Smooth;
            l["Humanize"] = Menu::Legit::Humanize;
            l["HitboxHead"] = Menu::Legit::HitboxHead;
            l["HitboxNeck"] = Menu::Legit::HitboxNeck;
            l["HitboxChest"] = Menu::Legit::HitboxChest;
            l["HitboxStomach"] = Menu::Legit::HitboxStomach;
            l["HitboxPelvis"] = Menu::Legit::HitboxPelvis;
            l["HitboxArms"] = Menu::Legit::HitboxArms;
            l["HitboxLegs"] = Menu::Legit::HitboxLegs;
            l["TargetMode"] = Menu::Legit::TargetMode;
            l["Triggerbot"] = Menu::Legit::Triggerbot;
            l["TriggerKey"] = Menu::Legit::TriggerKey;
            l["TriggerDelay"] = Menu::Legit::TriggerDelay;
            l["DrawTarget"] = Menu::Legit::DrawTarget;
            l["DrawFovFill"] = Menu::Legit::DrawFovFill;
            l["MaxDistance"] = Menu::Legit::MaxDistance;
            l["FlySniperOneShot"] = Menu::Legit::FlySniperOneShot;
            l["FlySniperKey"] = Menu::Legit::FlySniperKey;
            l["FlySniperCooldown"] = Menu::Legit::FlySniperCooldown;
            l["NoKeyRequired"] = Menu::Legit::NoKeyRequired;
            j["legit"] = l;
        }

        // ── HvH ──
        {
            json h;
            h["Enabled"] = Menu::HvH::Enabled;
            h["AimKey"] = Menu::HvH::AimKey;
            h["AutoFire"] = Menu::HvH::AutoFire;
            h["Silent"] = Menu::HvH::Silent;
            h["VisibleCheck"] = Menu::HvH::VisibleCheck;
            h["TeamCheck"] = Menu::HvH::TeamCheck;
            h["Fov"] = Menu::HvH::Fov;
            h["Hitchance"] = Menu::HvH::Hitchance;
            h["MinDamage"] = Menu::HvH::MinDamage;
            h["Smooth"] = Menu::HvH::Smooth;
            h["AutoPeekExt"] = Menu::HvH::AutoPeekExt;
            h["AutoPeekExtKey"] = Menu::HvH::AutoPeekExtKey;
            h["FakeDuckExt"] = Menu::HvH::FakeDuckExt;
            h["DoubleTapExt"] = Menu::HvH::DoubleTapExt;
            h["DelayShotExt"] = Menu::HvH::DelayShotExt;
            h["DelayShotMsExt"] = Menu::HvH::DelayShotMsExt;
            h["AutowallExt"] = Menu::HvH::AutowallExt;
            h["MinAutowallDmgExt"] = Menu::HvH::MinAutowallDmgExt;
            j["hvh"] = h;
        }

        // ── AntiAim ──
        {
            json a;
            a["Enabled"] = Menu::AntiAim::Enabled;
            a["PitchMode"] = Menu::AntiAim::PitchMode;
            a["YawBase"] = Menu::AntiAim::YawBase;
            a["YawAdd"] = Menu::AntiAim::YawAdd;
            a["Jitter"] = Menu::AntiAim::Jitter;
            a["JitterRange"] = Menu::AntiAim::JitterRange;
            a["FakeLag"] = Menu::AntiAim::FakeLag;
            a["FakeLagAmount"] = Menu::AntiAim::FakeLagAmount;
            a["Desync"] = Menu::AntiAim::Desync;
            a["DesyncAmount"] = Menu::AntiAim::DesyncAmount;
            a["FakeDuck"] = Menu::AntiAim::FakeDuck;
            a["FakeDuckKey"] = Menu::AntiAim::FakeDuckKey;
            j["aa"] = a;
        }

        // ── Misc ──
        {
            json m;
            m["BunnyHop"] = Menu::Misc::BunnyHop;
            m["AutoStrafe"] = Menu::Misc::AutoStrafe;
            m["EdgeJump"] = Menu::Misc::EdgeJump;
            m["EdgeJumpKey"] = Menu::Misc::EdgeJumpKey;
            m["ThirdPersonDist"] = Menu::Misc::ThirdPersonDist;
            m["ThirdPersonKey"] = Menu::Misc::ThirdPersonKey;
            m["FieldOfView"] = Menu::Misc::FieldOfView;
            m["KillEffect"] = Menu::Misc::KillEffect;
            m["KillSoundSel"] = Menu::Misc::KillSoundSel;
            m["KillSoundCustom"] = Menu::Misc::KillSoundCustom;
            m["NadeHelper"] = Menu::Misc::NadeHelper;
            m["NadeHelperActive"] = Menu::Misc::NadeHelperActive;
            m["SpectatorList"] = Menu::Misc::SpectatorList;
            m["SpecListEnemiesOnly"] = Menu::Misc::SpecListEnemiesOnly;
            m["SpecListPosX"] = Menu::Misc::SpecListPosX;
            m["SpecListPosY"] = Menu::Misc::SpecListPosY;
            m["HitSound"] = Menu::Misc::HitSound;
            m["HitSoundSel"] = Menu::Misc::HitSoundSel;
            m["HitSoundVolume"] = Menu::Misc::HitSoundVolume;
            m["KillSound"] = Menu::Misc::KillSound;
            m["NoRecoil"] = Menu::Misc::NoRecoil;
            m["NoSpread"] = Menu::Misc::NoSpread;
            m["RecoilScale"] = Menu::Misc::RecoilScale;
            m["InstantReload"] = Menu::Misc::InstantReload;
            m["FastSwitch"] = Menu::Misc::FastSwitch;
            j["misc"] = m;
        }

        // ── World ──
        {
            json w;
            w["Enabled"] = Menu::World::Enabled;
            w["Rain"] = Menu::World::Rain;
            w["Snow"] = Menu::World::Snow;
            w["NoFlash"] = Menu::World::NoFlash;
            w["NoSmoke"] = Menu::World::NoSmoke;
            w["SkyboxChanger"] = Menu::World::SkyboxChanger;
            w["SkyboxSel"] = Menu::World::SkyboxSel;
            w["SkyboxBrightness"] = Menu::World::SkyboxBrightness;
            w["CustomFog"] = Menu::World::CustomFog;
            w["FogDensity"] = Menu::World::FogDensity;
            w["FogR"] = Menu::World::FogR;
            w["FogG"] = Menu::World::FogG;
            w["FogB"] = Menu::World::FogB;
            j["world"] = w;
        }

        // ── Settings ──
        {
            json s;
            s["UIScale"] = Menu::Settings::UIScale;
            s["StreamProof"] = Menu::Settings::StreamProof;
            s["MenuKey"] = Menu::Settings::MenuKey;
            s["PanicKey"] = Menu::Settings::PanicKey;
            s["LanguageIndex"] = Menu::Settings::LanguageIndex;
            j["settings"] = s;
        }

        // ── Keybinds ──
        j["keybinds"] = Keybinds::Serialize();

        return j;
    }

    // ═══════════════════════════════════════════════════════════════
    //  DESERIALIZE
    // ═══════════════════════════════════════════════════════════════
    static void DeserializeAll(const json& j) {
        // ── UI ──
        if (j.contains("ui")) {
            auto& u = j["ui"];
            Menu::UI::fontSize = u.value("fontSize", Menu::UI::fontSize);
            Menu::UI::animationSpeed = u.value("animationSpeed", Menu::UI::animationSpeed);
            Menu::UI::contentFade = u.value("contentFade", Menu::UI::contentFade);
            Menu::UI::compactMode = u.value("compactMode", Menu::UI::compactMode);
            if (u.contains("accentColor") && u["accentColor"].is_array()) {
                auto& a = u["accentColor"];
                for (int i = 0; i < 4 && i < (int)a.size(); ++i)
                    Menu::UI::accentColor[i] = a[i].get<float>();
            }
            if (u.contains("accent2Color") && u["accent2Color"].is_array()) {
                auto& a = u["accent2Color"];
                for (int i = 0; i < 4 && i < (int)a.size(); ++i)
                    Menu::UI::accent2Color[i] = a[i].get<float>();
            }
            if (u.contains("accent3Color") && u["accent3Color"].is_array()) {
                auto& a = u["accent3Color"];
                for (int i = 0; i < 4 && i < (int)a.size(); ++i)
                    Menu::UI::accent3Color[i] = a[i].get<float>();
            }
            if (u.contains("bgColor") && u["bgColor"].is_array()) {
                auto& a = u["bgColor"];
                for (int i = 0; i < 4 && i < (int)a.size(); ++i)
                    Menu::UI::bgColor[i] = a[i].get<float>();
            }
            if (u.contains("cardColor") && u["cardColor"].is_array()) {
                auto& a = u["cardColor"];
                for (int i = 0; i < 4 && i < (int)a.size(); ++i)
                    Menu::UI::cardColor[i] = a[i].get<float>();
            }
            if (u.contains("borderColor") && u["borderColor"].is_array()) {
                auto& a = u["borderColor"];
                for (int i = 0; i < 4 && i < (int)a.size(); ++i)
                    Menu::UI::borderColor[i] = a[i].get<float>();
            }
            Menu::UI::wmEnabled = u.value("wmEnabled", Menu::UI::wmEnabled);
            Menu::UI::wmShowAvatar = u.value("wmShowAvatar", Menu::UI::wmShowAvatar);
            Menu::UI::wmShowName = u.value("wmShowName", Menu::UI::wmShowName);
            Menu::UI::wmShowConfig = u.value("wmShowConfig", Menu::UI::wmShowConfig);
            Menu::UI::wmShowTime = u.value("wmShowTime", Menu::UI::wmShowTime);
            Menu::UI::wmShowUptime = u.value("wmShowUptime", Menu::UI::wmShowUptime);
            Menu::UI::wmShowPing = u.value("wmShowPing", Menu::UI::wmShowPing);
            Menu::UI::wmShowServer = u.value("wmShowServer", Menu::UI::wmShowServer);
            Menu::UI::wmShowFps = u.value("wmShowFps", Menu::UI::wmShowFps);
            Menu::UI::wmShowSteamId = u.value("wmShowSteamId", Menu::UI::wmShowSteamId);
            Menu::UI::wmShowFeatures = u.value("wmShowFeatures", Menu::UI::wmShowFeatures);
            Menu::UI::wmScale = u.value("wmScale", Menu::UI::wmScale);
            Menu::UI::wmPadding = u.value("wmPadding", Menu::UI::wmPadding);
            Menu::UI::wmRounding = u.value("wmRounding", Menu::UI::wmRounding);
            Menu::UI::wmGradient = u.value("wmGradient", Menu::UI::wmGradient);
            Menu::UI::wmGlow = u.value("wmGlow", Menu::UI::wmGlow);
            Menu::UI::wmShimmer = u.value("wmShimmer", Menu::UI::wmShimmer);
        }

        // ── ESP ──
        if (j.contains("esp")) {
            auto& e = j["esp"];
            Menu::ESP::Enabled = e.value("Enabled", Menu::ESP::Enabled);
            Menu::ESP::Box = e.value("Box", Menu::ESP::Box);
            Menu::ESP::BoxStyle = e.value("BoxStyle", Menu::ESP::BoxStyle);
            Menu::ESP::Filled = e.value("Filled", Menu::ESP::Filled);
            Menu::ESP::FillAlpha = e.value("FillAlpha", Menu::ESP::FillAlpha);
            Menu::ESP::Health = e.value("Health", Menu::ESP::Health);
            Menu::ESP::Name = e.value("Name", Menu::ESP::Name);
            Menu::ESP::Weapon = e.value("Weapon", Menu::ESP::Weapon);
            Menu::ESP::Skeleton = e.value("Skeleton", Menu::ESP::Skeleton);
            Menu::ESP::SkeletonTeam = e.value("SkeletonTeam", Menu::ESP::SkeletonTeam);
            Menu::ESP::SkeletonThickness = e.value("SkeletonThickness", Menu::ESP::SkeletonThickness);
            Menu::ESP::HeadDot = e.value("HeadDot", Menu::ESP::HeadDot);
            Menu::ESP::TeamCheck = e.value("TeamCheck", Menu::ESP::TeamCheck);
            Menu::ESP::MaxDistance = e.value("MaxDistance", Menu::ESP::MaxDistance);
            Menu::ESP::UnlimitedDistance = e.value("UnlimitedDistance", Menu::ESP::UnlimitedDistance);
            Menu::ESP::ShowStates = e.value("ShowStates", Menu::ESP::ShowStates);
            Menu::ESP::OffscreenIndicator = e.value("OffscreenIndicator", Menu::ESP::OffscreenIndicator);
        }

        // ── Legit ──
        if (j.contains("legit")) {
            auto& l = j["legit"];
            Menu::Legit::Enabled = l.value("Enabled", Menu::Legit::Enabled);
            Menu::Legit::AimKey = l.value("AimKey", Menu::Legit::AimKey);
            Menu::Legit::AutoFire = l.value("AutoFire", Menu::Legit::AutoFire);
            Menu::Legit::VisibleCheck = l.value("VisibleCheck", Menu::Legit::VisibleCheck);
            Menu::Legit::TeamCheck = l.value("TeamCheck", Menu::Legit::TeamCheck);
            Menu::Legit::Fov = l.value("Fov", Menu::Legit::Fov);
            Menu::Legit::DrawFov = l.value("DrawFov", Menu::Legit::DrawFov);
            Menu::Legit::FovCircleAlpha = l.value("FovCircleAlpha", Menu::Legit::FovCircleAlpha);
            Menu::Legit::FovCircleThickness = l.value("FovCircleThickness", Menu::Legit::FovCircleThickness);
            Menu::Legit::Smooth = l.value("Smooth", Menu::Legit::Smooth);
            Menu::Legit::Humanize = l.value("Humanize", Menu::Legit::Humanize);
            Menu::Legit::HitboxHead = l.value("HitboxHead", Menu::Legit::HitboxHead);
            Menu::Legit::HitboxNeck = l.value("HitboxNeck", Menu::Legit::HitboxNeck);
            Menu::Legit::HitboxChest = l.value("HitboxChest", Menu::Legit::HitboxChest);
            Menu::Legit::HitboxStomach = l.value("HitboxStomach", Menu::Legit::HitboxStomach);
            Menu::Legit::HitboxPelvis = l.value("HitboxPelvis", Menu::Legit::HitboxPelvis);
            Menu::Legit::HitboxArms = l.value("HitboxArms", Menu::Legit::HitboxArms);
            Menu::Legit::HitboxLegs = l.value("HitboxLegs", Menu::Legit::HitboxLegs);
            Menu::Legit::TargetMode = l.value("TargetMode", Menu::Legit::TargetMode);
            Menu::Legit::Triggerbot = l.value("Triggerbot", Menu::Legit::Triggerbot);
            Menu::Legit::TriggerKey = l.value("TriggerKey", Menu::Legit::TriggerKey);
            Menu::Legit::TriggerDelay = l.value("TriggerDelay", Menu::Legit::TriggerDelay);
            Menu::Legit::DrawTarget = l.value("DrawTarget", Menu::Legit::DrawTarget);
            Menu::Legit::DrawFovFill = l.value("DrawFovFill", Menu::Legit::DrawFovFill);
            Menu::Legit::MaxDistance = l.value("MaxDistance", Menu::Legit::MaxDistance);
            Menu::Legit::FlySniperOneShot = l.value("FlySniperOneShot", Menu::Legit::FlySniperOneShot);
            Menu::Legit::FlySniperKey = l.value("FlySniperKey", Menu::Legit::FlySniperKey);
            Menu::Legit::FlySniperCooldown = l.value("FlySniperCooldown", Menu::Legit::FlySniperCooldown);
            Menu::Legit::NoKeyRequired = l.value("NoKeyRequired", Menu::Legit::NoKeyRequired);
        }

        // ── HvH ──
        if (j.contains("hvh")) {
            auto& h = j["hvh"];
            Menu::HvH::Enabled = h.value("Enabled", Menu::HvH::Enabled);
            Menu::HvH::AimKey = h.value("AimKey", Menu::HvH::AimKey);
            Menu::HvH::AutoFire = h.value("AutoFire", Menu::HvH::AutoFire);
            Menu::HvH::Silent = h.value("Silent", Menu::HvH::Silent);
            Menu::HvH::VisibleCheck = h.value("VisibleCheck", Menu::HvH::VisibleCheck);
            Menu::HvH::TeamCheck = h.value("TeamCheck", Menu::HvH::TeamCheck);
            Menu::HvH::Fov = h.value("Fov", Menu::HvH::Fov);
            Menu::HvH::Hitchance = h.value("Hitchance", Menu::HvH::Hitchance);
            Menu::HvH::MinDamage = h.value("MinDamage", Menu::HvH::MinDamage);
            Menu::HvH::Smooth = h.value("Smooth", Menu::HvH::Smooth);
            Menu::HvH::AutoPeekExt = h.value("AutoPeekExt", Menu::HvH::AutoPeekExt);
            Menu::HvH::AutoPeekExtKey = h.value("AutoPeekExtKey", Menu::HvH::AutoPeekExtKey);
            Menu::HvH::FakeDuckExt = h.value("FakeDuckExt", Menu::HvH::FakeDuckExt);
            Menu::HvH::DoubleTapExt = h.value("DoubleTapExt", Menu::HvH::DoubleTapExt);
            Menu::HvH::DelayShotExt = h.value("DelayShotExt", Menu::HvH::DelayShotExt);
            Menu::HvH::DelayShotMsExt = h.value("DelayShotMsExt", Menu::HvH::DelayShotMsExt);
            Menu::HvH::AutowallExt = h.value("AutowallExt", Menu::HvH::AutowallExt);
            Menu::HvH::MinAutowallDmgExt = h.value("MinAutowallDmgExt", Menu::HvH::MinAutowallDmgExt);
        }

        // ── AntiAim ──
        if (j.contains("aa")) {
            auto& a = j["aa"];
            Menu::AntiAim::Enabled = a.value("Enabled", Menu::AntiAim::Enabled);
            Menu::AntiAim::PitchMode = a.value("PitchMode", Menu::AntiAim::PitchMode);
            Menu::AntiAim::YawBase = a.value("YawBase", Menu::AntiAim::YawBase);
            Menu::AntiAim::YawAdd = a.value("YawAdd", Menu::AntiAim::YawAdd);
            Menu::AntiAim::Jitter = a.value("Jitter", Menu::AntiAim::Jitter);
            Menu::AntiAim::JitterRange = a.value("JitterRange", Menu::AntiAim::JitterRange);
            Menu::AntiAim::FakeLag = a.value("FakeLag", Menu::AntiAim::FakeLag);
            Menu::AntiAim::FakeLagAmount = a.value("FakeLagAmount", Menu::AntiAim::FakeLagAmount);
            Menu::AntiAim::Desync = a.value("Desync", Menu::AntiAim::Desync);
            Menu::AntiAim::DesyncAmount = a.value("DesyncAmount", Menu::AntiAim::DesyncAmount);
            Menu::AntiAim::FakeDuck = a.value("FakeDuck", Menu::AntiAim::FakeDuck);
            Menu::AntiAim::FakeDuckKey = a.value("FakeDuckKey", Menu::AntiAim::FakeDuckKey);
        }

        // ── Misc ──
        if (j.contains("misc")) {
            auto& m = j["misc"];
            Menu::Misc::BunnyHop = m.value("BunnyHop", Menu::Misc::BunnyHop);
            Menu::Misc::AutoStrafe = m.value("AutoStrafe", Menu::Misc::AutoStrafe);
            Menu::Misc::EdgeJump = m.value("EdgeJump", Menu::Misc::EdgeJump);
            Menu::Misc::EdgeJumpKey = m.value("EdgeJumpKey", Menu::Misc::EdgeJumpKey);
            Menu::Misc::ThirdPersonDist = m.value("ThirdPersonDist", Menu::Misc::ThirdPersonDist);
            Menu::Misc::ThirdPersonKey = m.value("ThirdPersonKey", Menu::Misc::ThirdPersonKey);
            Menu::Misc::FieldOfView = m.value("FieldOfView", Menu::Misc::FieldOfView);
            Menu::Misc::KillEffect = m.value("KillEffect", Menu::Misc::KillEffect);
            Menu::Misc::KillSoundSel = m.value("KillSoundSel", Menu::Misc::KillSoundSel);
            std::string ksc = m.value("KillSoundCustom", std::string(""));
            if (!ksc.empty()) strncpy_s(Menu::Misc::KillSoundCustom, ksc.c_str(), _TRUNCATE);
            Menu::Misc::NadeHelper = m.value("NadeHelper", Menu::Misc::NadeHelper);
            Menu::Misc::NadeHelperActive = m.value("NadeHelperActive", Menu::Misc::NadeHelperActive);
            Menu::Misc::SpectatorList = m.value("SpectatorList", Menu::Misc::SpectatorList);
            Menu::Misc::SpecListEnemiesOnly = m.value("SpecListEnemiesOnly", Menu::Misc::SpecListEnemiesOnly);
            Menu::Misc::SpecListPosX = m.value("SpecListPosX", Menu::Misc::SpecListPosX);
            Menu::Misc::SpecListPosY = m.value("SpecListPosY", Menu::Misc::SpecListPosY);
            Menu::Misc::HitSound = m.value("HitSound", Menu::Misc::HitSound);
            Menu::Misc::HitSoundSel = m.value("HitSoundSel", Menu::Misc::HitSoundSel);
            Menu::Misc::HitSoundVolume = m.value("HitSoundVolume", Menu::Misc::HitSoundVolume);
            Menu::Misc::KillSound = m.value("KillSound", Menu::Misc::KillSound);
            Menu::Misc::NoRecoil = m.value("NoRecoil", Menu::Misc::NoRecoil);
            Menu::Misc::NoSpread = m.value("NoSpread", Menu::Misc::NoSpread);
            Menu::Misc::RecoilScale = m.value("RecoilScale", Menu::Misc::RecoilScale);
            Menu::Misc::InstantReload = m.value("InstantReload", Menu::Misc::InstantReload);
            Menu::Misc::FastSwitch = m.value("FastSwitch", Menu::Misc::FastSwitch);
        }

        // ── World ──
        if (j.contains("world")) {
            auto& w = j["world"];
            Menu::World::Enabled = w.value("Enabled", Menu::World::Enabled);
            Menu::World::Rain = w.value("Rain", Menu::World::Rain);
            Menu::World::Snow = w.value("Snow", Menu::World::Snow);
            Menu::World::NoFlash = w.value("NoFlash", Menu::World::NoFlash);
            Menu::World::NoSmoke = w.value("NoSmoke", Menu::World::NoSmoke);
            Menu::World::SkyboxChanger = w.value("SkyboxChanger", Menu::World::SkyboxChanger);
            Menu::World::SkyboxSel = w.value("SkyboxSel", Menu::World::SkyboxSel);
            Menu::World::SkyboxBrightness = w.value("SkyboxBrightness", Menu::World::SkyboxBrightness);
            Menu::World::CustomFog = w.value("CustomFog", Menu::World::CustomFog);
            Menu::World::FogDensity = w.value("FogDensity", Menu::World::FogDensity);
            Menu::World::FogR = w.value("FogR", Menu::World::FogR);
            Menu::World::FogG = w.value("FogG", Menu::World::FogG);
            Menu::World::FogB = w.value("FogB", Menu::World::FogB);
        }

        // ── Settings ──
        if (j.contains("settings")) {
            auto& s = j["settings"];
            Menu::Settings::UIScale = s.value("UIScale", Menu::Settings::UIScale);
            Menu::Settings::StreamProof = s.value("StreamProof", Menu::Settings::StreamProof);
            Menu::Settings::MenuKey = s.value("MenuKey", Menu::Settings::MenuKey);
            Menu::Settings::PanicKey = s.value("PanicKey", Menu::Settings::PanicKey);
            Menu::Settings::LanguageIndex = s.value("LanguageIndex", Menu::Settings::LanguageIndex);
        }

        // ── Keybinds ──
        if (j.contains("keybinds")) {
            std::string kbStr = j["keybinds"].dump();
            Keybinds::Deserialize(kbStr);
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  PUBLIC
    // ═══════════════════════════════════════════════════════════════
    void Init() {
        ConfigsDir();

        fs::path settingsPath = RootPath() / "config_settings.json";   // ★ fix
        if (fs::exists(settingsPath)) {
            try {
                std::ifstream f(settingsPath);
                json j; f >> j;
                g_settings.autoSaveOnExit = j.value("autoSaveOnExit", true);
                g_settings.autoSaveOnChange = j.value("autoSaveOnChange", true);
                g_settings.loadOnStartup = j.value("loadOnStartup", true);
                g_settings.hwidLockNew = j.value("hwidLockNew", false);
                g_settings.autoSaveDelay = j.value("autoSaveDelay", 5.0f);
            }
            catch (...) {}
        }

        if (g_settings.loadOnStartup) {
            if (Exists(s_currentProfile)) {
                Load(s_currentProfile);
                Log("[Config] Auto-loaded: default.kroshik");
            }
            else {
                Log("[Config] No default config — using current settings");
            }
        }
    }

    void SaveCurrent() { SaveAs(s_currentProfile); }

    void LoadCurrent() {
        if (Exists(s_currentProfile))
            Load(s_currentProfile);
    }

    bool SaveAs(const std::string& name) {
        if (name.empty()) return false;

        json j = SerializeAll();
        std::string jsonStr = j.dump();

        auto path = ProfilePath(name).string();
        bool ok = KroshikFormat::SaveToFile(
            path, jsonStr,
            /*encrypt=*/   true,
            /*compress=*/  true,
            /*hwidLock=*/  g_settings.hwidLockNew
        );

        if (ok) {
            s_currentProfile = name;
            s_lastSerialized = jsonStr;
            Log(("[Config] Saved: " + name + KroshikFormat::EXT).c_str());
        }
        return ok;
    }

    bool Load(const std::string& name) {
        auto path = ProfilePath(name).string();

        std::string jsonStr;
        std::string error;
        if (!KroshikFormat::LoadFromFile(path, jsonStr, &error)) {
            Log(("[Config] Load failed: " + error).c_str());
            return false;
        }

        try {
            json j = json::parse(jsonStr);
            DeserializeAll(j);
            s_currentProfile = name;
            s_lastSerialized = jsonStr;
            Log(("[Config] Loaded: " + name).c_str());
            return true;
        }
        catch (std::exception& e) {
            Log(("[Config] JSON parse error: " + std::string(e.what())).c_str());
            return false;
        }
    }

    bool Delete(const std::string& name) {
        auto path = ProfilePath(name);
        std::error_code ec;
        bool ok = fs::remove(path, ec);
        if (ok) Log(("[Config] Deleted: " + name).c_str());
        return ok;
    }

    bool Exists(const std::string& name) {
        return fs::exists(ProfilePath(name));
    }

    std::vector<std::string> ListProfiles() {
        std::vector<std::string> result;
        std::error_code ec;
        for (auto& entry : fs::directory_iterator(ConfigsDir(), ec)) {
            if (!entry.is_regular_file()) continue;
            auto path = entry.path();
            if (path.extension() != KroshikFormat::EXT) continue;
            result.push_back(path.stem().string());
        }
        std::sort(result.begin(), result.end());
        return result;
    }

    const std::string& CurrentProfile() { return s_currentProfile; }
    void SetCurrentProfile(const std::string& name) { s_currentProfile = name; }

    std::string GetProfileTimestamp(const std::string& name) {
        auto path = ProfilePath(name);
        if (!fs::exists(path)) return "";

        std::error_code ec;
        auto ftime = fs::last_write_time(path, ec);
        if (ec) return "";

        // ★ Правильная конвертация file_time_type → time_t
        auto now_file = fs::file_time_type::clock::now();
        auto now_sys = std::chrono::system_clock::now();
        auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            ftime - now_file + now_sys);
        std::time_t tt = std::chrono::system_clock::to_time_t(sctp);

        struct tm ti;
        localtime_s(&ti, &tt);
        char buf[64];
        strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M", &ti);
        return buf;
    }

    // ═══════════════════════════════════════════════════════════════
    //  CLIPBOARD
    // ═══════════════════════════════════════════════════════════════
    static const char* B64_TABLE =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    bool ExportToClipboard() {
        json j = SerializeAll();
        std::string jsonStr = j.dump();

        auto blob = KroshikFormat::Pack(jsonStr, true, true, false);
        if (blob.empty()) return false;

        std::string b64;
        b64.reserve(((blob.size() + 2) / 3) * 4);
        for (size_t i = 0; i < blob.size(); i += 3) {
            uint32_t v = (blob[i] << 16);
            if (i + 1 < blob.size()) v |= (blob[i + 1] << 8);
            if (i + 2 < blob.size()) v |= blob[i + 2];
            b64 += B64_TABLE[(v >> 18) & 0x3F];
            b64 += B64_TABLE[(v >> 12) & 0x3F];
            b64 += (i + 1 < blob.size()) ? B64_TABLE[(v >> 6) & 0x3F] : '=';
            b64 += (i + 2 < blob.size()) ? B64_TABLE[v & 0x3F] : '=';
        }

        std::string payload = "KROSHIK:" + b64;

        if (!OpenClipboard(nullptr)) return false;
        EmptyClipboard();
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, payload.size() + 1);
        if (hMem) {
            memcpy(GlobalLock(hMem), payload.c_str(), payload.size() + 1);
            GlobalUnlock(hMem);
            SetClipboardData(CF_TEXT, hMem);
        }
        CloseClipboard();

        Log("[Config] Exported to clipboard");
        return true;
    }

    bool ImportFromClipboard() {
        if (!OpenClipboard(nullptr)) return false;
        HANDLE hData = GetClipboardData(CF_TEXT);
        if (!hData) { CloseClipboard(); return false; }

        const char* text = (const char*)GlobalLock(hData);
        std::string payload = text ? text : "";
        GlobalUnlock(hData);
        CloseClipboard();

        if (payload.empty()) return false;
        if (payload.rfind("KROSHIK:", 0) == 0) payload = payload.substr(8);

        static int8_t rev[256];
        static bool revInit = false;
        if (!revInit) {
            memset(rev, -1, sizeof(rev));
            for (int i = 0; i < 64; ++i) rev[(uint8_t)B64_TABLE[i]] = (int8_t)i;
            revInit = true;
        }

        std::vector<uint8_t> blob;
        blob.reserve((payload.size() / 4) * 3);
        uint32_t buf = 0;
        int bits = 0;
        for (char c : payload) {
            if (c == '=' || c == '\n' || c == '\r' || c == ' ') continue;
            int8_t v = rev[(uint8_t)c];
            if (v < 0) continue;
            buf = (buf << 6) | v;
            bits += 6;
            if (bits >= 8) {
                bits -= 8;
                blob.push_back((buf >> bits) & 0xFF);
            }
        }

        std::string error;
        std::string jsonStr = KroshikFormat::Unpack(blob, &error);
        if (jsonStr.empty()) {
            Log(("[Config] Import failed: " + error).c_str());
            return false;
        }

        try {
            json j = json::parse(jsonStr);
            DeserializeAll(j);
            Log("[Config] Imported from clipboard");
            return true;
        }
        catch (...) {
            Log("[Config] JSON parse error on import");
            return false;
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  AUTO-SAVE
    // ═══════════════════════════════════════════════════════════════
    void TickAutoSave(float dt) {
        if (!g_settings.autoSaveOnChange) return;

        s_autoSaveTimer += dt;
        if (s_autoSaveTimer < g_settings.autoSaveDelay) return;
        s_autoSaveTimer = 0.f;

        json j = SerializeAll();
        std::string cur = j.dump();

        if (cur != s_lastSerialized) {
            s_lastSerialized = cur;
            SaveAs(s_currentProfile);
        }
    }

    void OnExit() {
        if (g_settings.autoSaveOnExit) {
            SaveCurrent();
            Log("[Config] Auto-saved on exit");
        }

        fs::path settingsPath = RootPath() / "config_settings.json";   // ★ fix
        try {
            json j;
            j["autoSaveOnExit"] = g_settings.autoSaveOnExit;
            j["autoSaveOnChange"] = g_settings.autoSaveOnChange;
            j["loadOnStartup"] = g_settings.loadOnStartup;
            j["hwidLockNew"] = g_settings.hwidLockNew;
            j["autoSaveDelay"] = g_settings.autoSaveDelay;

            std::ofstream f(settingsPath);
            f << j.dump(4);
        }
        catch (...) {}
    }

} // namespace Config