// Menu.h — Kroshik v7 · Obsidian Atelier
#pragma once
#include <Windows.h>
#include "imgui/imgui.h"
#include "MenuStyle.h"
#include "MenuAnim.h"

namespace Menu {

    // ═══════════════════════════════════════════════════════════════
    //  GLOBAL STATE
    // ═══════════════════════════════════════════════════════════════
    extern float g_openAnim;
    extern ImVec2 g_logoScreenPos;
    extern float  g_logoSize;
    extern bool   g_logoValid;

    // Live rectangle of the main shell, published every frame. The detached
    // navigation rail docks itself against these edges.
    extern ImVec2 g_shellPos;
    extern ImVec2 g_shellSize;

    namespace Layout {
        extern float windowW;
        extern float windowH;
        extern float sidebarW;
        extern float topbarH;
        extern float footerH;
        extern float contentPad;
        extern float rowH;
    }

    // Which edge of the main window the detached navigation rail docks to.
    enum SidebarDock : int {
        DOCK_LEFT = 0,
        DOCK_RIGHT,
        DOCK_TOP,
        DOCK_BOTTOM,
        DOCK_COUNT
    };

    namespace UI {
        extern float bg[4];
        extern float sidebarBg[4];
        extern float cardBg[4];
        extern float topbarBg[4];
        extern float border[4];

        extern float text[4];
        extern float textDim[4];
        extern float textMute[4];

        extern float accent[4];
        extern float accent2[4];
        extern float accent3[4];
        extern float accentGlow[4];
        extern float success[4];
        extern float danger[4];
        extern float warn[4];

        extern int   fontSize;
        extern float windowRound;
        extern float cardRound;
        extern float frameRound;

        extern bool  showHeader;
        extern bool  showFooter;
        extern bool  animatedOpen;
        extern bool  compactMode;
        extern bool  showPreview;
        extern float animationSpeed;
        extern float contentFade;
        extern float glassAlpha;
        extern bool  glassBlur;
        extern float padding;
        extern int   gridColumns;

        extern int   theme;

        // ─── Custom accent ───
        extern bool  useCustomAccent;
        extern float customAccent[4];

        // ─── Shell customisation ───
        extern float uiScale;
        extern float fontScale;
        extern float density;
        extern float sidebarWidth;
        extern bool  sidebarCollapsed;
        extern bool  sidebarShowIcons;
        extern bool  sidebarShowLabels;
        extern bool  sidebarShowPinned;
        extern bool  sidebarShowSearch;
        extern bool  sidebarShowProfile;
        extern bool  showBreadcrumb;
        extern bool  showStatus;
        extern bool  showSearch;
        extern bool  showQuickActions;
        extern bool  showPageBadges;
        extern int   pageHeadingStyle;
        extern int   titlebarStyle;
        extern int   backgroundStyle;
        extern float contentMaxWidth;
        extern float previewWidth;
        extern float panelOpacity;
        extern float auroraIntensity;
        extern float grainIntensity;
        extern float glowIntensity;
        extern float vignetteIntensity;
        extern bool  backgroundGrid;
        extern bool  windowLocked;
        extern bool  windowPinned;
        extern bool  showTooltips;
        extern bool  showPinButtons;
        extern bool  showRecentPages;
        extern bool  showHomeHero;
        extern bool  reduceMotion;

        // ─── Detached sidebar ───
        extern int   sidebarDock;       // SidebarDock
        extern float sidebarGap;
        extern bool  showDevBadges;

        // ─── Splash intro ───
        extern bool  splashEnabled;
        extern float splashDuration;
        extern float splashLogoScale;
        extern float splashGlow;
        extern float splashSpinSpeed;
        extern float splashFade;
        extern bool  splashSkipHint;
        extern bool  splashReplayRequested;

        // ─── Watermark ───
        extern bool  wmEnabled;
        extern bool  wmShowAvatar;
        extern bool  wmShowName;
        extern bool  wmShowConfig;
        extern bool  wmShowTime;
        extern bool  wmShowUptime;
        extern bool  wmShowPing;
        extern bool  wmShowServer;
        extern bool  wmShowFps;
        extern bool  wmShowSteamId;
        extern bool  wmShowFeatures;
        extern bool  wmShowBinds;
        extern float wmScale;
        extern int   wmPadding;
        extern int   wmRounding;
        extern bool  wmGradient;
        extern bool  wmGlow;
        extern bool  wmShimmer;
        extern float wmPosX;
        extern float wmPosY;
        extern int   wmAnchor;

        // ─── Pins / recents (header-only, no extra translation unit) ───
        inline bool pinnedPages[1024] = {};
        inline int  pinnedOrder[64] = {};
        inline int  pinnedCount = 0;
        inline int  recentPages[8] = {};
        inline int  recentCount = 0;

        // LEGACY ALIASES
        inline float(&accentColor)[4] = accent;
        inline float(&accent2Color)[4] = accent2;
        inline float(&accent3Color)[4] = accent3;
        inline float(&bgColor)[4] = bg;
        inline float(&cardColor)[4] = cardBg;
        inline float(&borderColor)[4] = border;
    }

    namespace AnimCfg {
        inline bool& Enabled() { return Anim::g_enabled; }
        inline int& Preset() { return Anim::g_preset; }
        extern float GlobalSpeed;
    }

    namespace User {
        extern char Name[32];
        extern char Plan[32];
        extern ImTextureID Avatar;
        extern bool  AvatarLoaded;
        extern bool  ShowProfileMenu;
    }

    namespace Icons {
        extern const char* Logo;
        extern const char* Avatar;
        extern const char* Ru;
        extern const char* En;
        extern const char* Uk;
        extern const char* Tr;
        extern const char* Zh;
    }

    // ═══════════════════════════════════════════════════════════════
    //  FEATURES
    // ═══════════════════════════════════════════════════════════════
    namespace Legit {
        extern bool  Enabled;
        extern bool  WallCheck;
        extern int   AimKey;
        extern bool  AutoFire, VisibleCheck, TeamCheck;
        extern bool  SmokeCheck, FlashCheck;
        extern float Fov;
        extern bool  DrawFov;
        extern float FovCircleAlpha, FovCircleThickness;
        extern bool  DrawFovFill, FovRainbow;
        extern float Smooth, Humanize;
        extern float SmoothPitchMul, SmoothYawMul;
        extern float ReactionTime, SwitchHysteresis, RCS;
        extern bool  HitboxHead, HitboxNeck, HitboxChest;
        extern bool  HitboxStomach, HitboxPelvis;
        extern bool  HitboxArms, HitboxLegs, HitboxNearest;
        extern int   TargetMode, VisibleMode;
        extern bool  DrawTarget;
        extern float MaxDistance, MinDistance;
        extern bool  Triggerbot;
        extern int   TriggerKey;
        extern float TriggerDelay, TriggerFov;
        extern bool  TriggerCheckAmmo, TriggerCheckWall, TriggerHoldMode;
        extern bool  FlySniperOneShot;
        extern int   FlySniperKey;
        extern float FlySniperCooldown;
        extern bool  NoKeyRequired, VerboseLog;

        // ─── QuickStop ───
        extern bool  QuickStop;
        extern int   QuickStopMode;          // 0=Off, 1=Full, 2=Legit, 3=Slowwalk
        extern bool  QuickStopOnAim;
        extern int   QuickStopKey;
        extern int   QuickStopHoldMs;

        // ─── DelayShot ───
        extern bool  DelayShot;
        extern float DelayShotMs;
        extern bool  DelayShotExtrapolate;
        extern int   DelayShotTicks;

        // ─── AutoScope ───
        extern bool  AutoScope;
        extern float AutoScopeDelayMs;
        // ★ Silent Aim
        extern bool SilentAim;
        extern int  TapDelay;
    }

    namespace HvH {
        extern bool  Enabled;
        extern bool  WallCheck;
        extern int   AimKey;
        extern bool  AutoFire, Silent, VisibleCheck, TeamCheck;
        extern float Fov, Hitchance;
        extern int   MinDamage;
        extern float Smooth;
        extern bool  AutoScope, AutoWall;
        extern float MinAutowallDmg;
        extern bool  HitboxHead, HitboxChest, HitboxStomach;
        extern bool  HitboxPelvis, HitboxArms, HitboxLegs;
        extern bool  MultiPoint;
        extern float MultiPointScale, HeadScale, BodyScale;
        extern bool  AutoPeek, FakeDuck, DoubleTap, DelayShot;
        extern int   AutoPeekKey;
        extern float DelayShotMs;
        extern int   HistoryMode;
        extern bool  RemoveRecoil, RemoveSpread;
        extern bool  DuckPeekAssist, QuickPeekAssist;
        extern bool  ForceBaim, PreferSafePoint, Penetration;
        extern bool  AutoPeekExt, FakeDuckExt, DoubleTapExt;
        extern bool  DelayShotExt, AutowallExt;
        extern int   AutoPeekExtKey;
        extern float DelayShotMsExt, MinAutowallDmgExt;

        // ─── QuickStop ───
        extern bool  QuickStop;
        extern int   QuickStopMode;          // 0=Off, 1=Full, 2=Slowwalk
        extern bool  QuickStopOnAim;
        extern int   QuickStopKey;
        extern int   QuickStopHoldMs;

        // ─── DelayShot extras ───
        extern bool  DelayShotExtrapolate;
        extern int   DelayShotTicks;

        // ─── AutoScope delay ───
        extern float AutoScopeDelayMs;
        // ★ Silent Aim
        extern bool SilentAim;
        extern int  TapDelay;
    }

    namespace Aim {
        enum Mode { MODE_LEGIT = 0, MODE_RAGE = 1 };
        inline int Mode = MODE_LEGIT;
    }

    namespace AntiAim {
        extern bool  Enabled;
        extern int   PitchMode, YawBase;
        extern float YawAdd, YawSpinSpeed;
        extern bool  Jitter;
        extern float JitterRange;
        extern bool  Desync;
        extern float DesyncAmount;
        extern bool  FakeLag;
        extern float FakeLagAmount;
        extern bool  FakeDuck;
        extern int   FakeDuckKey;
        extern bool  HideShots, OnUseOnly;
        // ★ AnimBreak
        extern bool  AnimBreak;
        extern float AnimBreakCycle;
    }

    namespace ESP {
        extern bool  Enabled, TeamCheck, VisibleOnly;
        extern bool  UnlimitedDistance;
        extern float MaxDistance;

        extern bool  Box;
        extern int   BoxStyle;
        extern float BoxThickness, BoxRounding;
        extern bool  Filled;
        extern float FillAlpha;
        extern bool  BoxFill;
        extern float BoxFillAlpha;
        extern bool  BoxGradient;
        extern bool  BoxGlow;
        extern float BoxGlowIntensity, BoxGlowThickness;
        extern bool  BoxOutline;
        extern float BoxOutlineThickness;
        extern bool  BoxSplitByTeam;
        extern float BoxAlpha;
        extern float BoxColor[4];
        extern float BoxFillColor[4];
        extern float BoxGlowColor[4];
        extern float BoxOutlineColor[4];

        extern bool  Health, HealthText;
        extern int   HealthPos;
        extern float HealthAlpha;
        extern bool  HealthGlow;
        extern float HealthGlowIntensity;
        extern float HealthColorFull[4];
        extern float HealthColorLow[4];
        extern float HealthTextColor[4];

        extern bool  Armor, ArmorText;
        extern int   ArmorPos;
        extern float ArmorAlpha;
        extern bool  ArmorGlow;
        extern float ArmorGlowIntensity;
        extern float ArmorColor[4];
        extern float ArmorTextColor[4];

        extern bool  Name, NameBg;
        extern float NameAlpha;
        extern bool  NameGlow;
        extern float NameGlowIntensity;
        extern float NameColor[4];
        extern float NameBgColor[4];

        extern bool  Weapon, WeaponIcon;
        extern float WeaponAlpha;
        extern bool  WeaponGlow;
        extern float WeaponGlowIntensity;
        extern float WeaponColor[4];

        extern bool  Ammo;
        extern float AmmoAlpha;
        extern float AmmoColor[4];

        extern bool  Distance;
        extern float DistanceAlpha;
        extern bool  DistanceGlow;
        extern float DistanceGlowIntensity;
        extern float DistanceColor[4];

        extern bool  HeadDot;
        extern float HeadDotSize, HeadDotAlpha;
        extern bool  HeadDotGlow;
        extern float HeadDotGlowIntensity;
        extern float HeadDotColor[4];

        extern bool  ShowStates, TeamLogo, OffscreenIndicator;

        extern bool  Skeleton, SkeletonTeam;
        extern int   SkeletonStyle;
        extern float SkeletonThickness;
        extern bool  SkeletonName, SkeletonOutline;
        extern float SkeletonGlow, SkeletonAlpha;
        extern bool  SkeletonGlowOn;
        extern float SkeletonGlowIntensity;
        extern float SkeletonColor[4];

        extern bool  Chams, ChamsVisible, ChamsOccluded;
        extern int   ChamsStyle;
        extern bool  ChamsIgnoreZ, ChamsOnShot, ChamsBacktrack;
        extern bool  ChamsWeapon, ChamsArms, ChamsHands;
        extern float ChamsColor[4];
        extern float ChamsOccludedColor[4];
        extern float ChamsWeaponColor[4];
        extern float ChamsArmsColor[4];

        extern bool  Glow;
        extern int   GlowStyle;
        extern float GlowColor[4];
        extern float GlowBrightness;
        extern float GlowAlpha;
        extern bool  GlowThroughWalls;
        extern int   GlowRange;
        extern int   GlowRangeMin;
        extern bool  GlowTeamColor;
        extern bool  GlowForceAll;
        extern bool  GlowOnVisible;
        extern bool  GlowOnOccluded;
        extern bool  GlowFlash;
        extern float GlowFlashSpeed;
        extern float GlowFlashMin;
        extern bool  GlowOutline2;
        extern float GlowOutline2Color[4];
        extern float GlowIntensity;
        extern float GlowThickness;

        extern bool  Statuses;
        extern bool  StatusFlash;
        extern bool  StatusScoped;
        extern bool  StatusDefusing;
        extern bool  StatusReloading;
        extern bool  StatusKit;
        extern bool  StatusBomb;
        extern bool  StatusBombCarrier;
        extern bool  StatusMoney;
        extern bool  StatusArmor;
        extern bool  StatusHelmet;
        extern bool  StatusPing;
        extern bool  StatusAfk;
        extern bool  StatusBot;
        extern bool  StatusAPK;

        extern float MoneyColor[4];
        extern float PingColor[4];
        extern float BotColor[4];

        extern bool  Arrows;
        extern float ArrowSize, ArrowOffset;
        extern bool  ArrowShowDistance;
        extern float ArrowColor[4];

        extern float ColorTeam[4];
        extern float ColorEnemy[4];
        extern float ColorVisible[4];
        extern float ColorOccluded[4];

        extern bool  DrawFov, Rainbow;
        extern float FovRadius;

        // legacy aliases
        inline float(&ColorBox)[4] = BoxColor;
        inline float(&ColorBoxFill)[4] = BoxFillColor;
        inline float(&ColorBoxGlow)[4] = BoxGlowColor;
        inline float(&ColorBoxOutline)[4] = BoxOutlineColor;
        inline float(&ColorHealthFull)[4] = HealthColorFull;
        inline float(&ColorHealthLow)[4] = HealthColorLow;
        inline float(&ColorArmor)[4] = ArmorColor;
        inline float(&ColorName)[4] = NameColor;
        inline float(&ColorWeapon)[4] = WeaponColor;
        inline float(&ColorDistance)[4] = DistanceColor;
        inline float(&ColorHeadDot)[4] = HeadDotColor;
        inline float(&ColorSkeleton)[4] = SkeletonColor;
    }

    namespace World {
        extern bool  Enabled, Rain, Snow;
        extern bool  NoFlash, NoSmoke, NoDecals, NoSky;
        extern bool  SkyboxChanger;
        extern int   SkyboxSel;
        extern float SkyboxBrightness;
        extern bool  CustomFog;
        extern float FogDensity, FogR, FogG, FogB;
        extern bool  FullBright;
        extern bool  NoRecoil;
        extern bool  SkyboxTint;
        extern float SkyboxTintColor[4];
        extern float FogStart;
        extern float FogEnd;
        extern float FullBrightAmount;
        inline int   SkyPresetIndex = 0;
    }

    namespace Misc {
        extern bool  BunnyHop, AutoStrafe, EdgeJump;
        extern int   EdgeJumpKey;
        extern float ThirdPersonDist, ThirdPersonHeight;
        extern int   ThirdPersonKey;
        inline bool  ThirdPersonNoCollision = true;
        extern float FieldOfView;
        extern bool  NadeHelper, NadeHelperActive, NadeTrajectory;
        extern float NadeThrowStrength;
        extern bool  NadeTrajectoryBounces, NadeTrajectoryLanding;
        extern bool  NadeShowOnlyWithNade;
        extern float NadeMarkerRadius, NadeHelperFov;
        extern float NadeAimMarkerDistance;
        extern bool  NadeOnlyForHeld;
        extern bool  SpectatorList, SpecListEnemiesOnly;
        extern int   SpecListPosX, SpecListPosY;
        extern int   SpecListWidth, SpecListHeight;
        extern float SpecListResetTimeout;
        extern bool  HitSound;
        extern int   HitSoundSel;
        extern float HitSoundVolume;
        extern bool  KillSound, KillEffect;
        extern int   KillSoundSel;
        extern char  KillSoundCustom[128];
        extern bool  NoRecoil, NoSpread;
        extern float RecoilScale;
        extern bool  InstantReload, FastSwitch;
        extern int   AutoStrafeMode;
        extern bool  QuickStop;
        extern int   QuickStopKey;
        extern bool  Slowwalk;
        extern int   SlowwalkKey;
        extern float SlowwalkSpeed;

        extern bool SpecListWatchingOnly;
        extern bool SpecListShowMode;

        // Chat Spammer
        extern bool  ChatSpammer;
        extern int   ChatTarget;
        extern int   ChatDelay;
        extern bool  ChatRandom;
        extern char  ChatMessages[1024];
        extern bool  BombHud;
        extern bool  LastTickDefuse;
        extern float LastTickDefuseEps;
        extern float BombHudX;
        extern float BombHudY;
        extern float BombHudScale;

        // ─── Auto-Ez ───
        extern bool AutoEz;
        extern int  AutoEzDelay;
        extern bool AutoEzOnlyHeadshot;
        extern bool AutoEzRandom;
        extern char AutoEzFilePath[260];

        inline bool  NicknameTypewriter = false;
        inline char  NicknamePrefix[64] = "[kroshik v7] ";
        inline int   NicknameTypeSpeedMs = 500;

        inline bool  RandomNickname = false;
        inline int   RandomNickMode = 0;
        inline int   RandomNickIntervalMs = 1000;
        inline bool  PedalEnabled = false;
        inline float PedalSmooth = 0.2f;

        // ─── AutoPeek (Misc) ───
        extern bool  AutoPeek;
        extern int   AutoPeekKey;
        extern bool  AutoPeekDrawCircle;
        extern float AutoPeekCircleRadius;
        extern float AutoPeekCircleAlpha;
        extern float AutoPeekCircleThickness;
        extern float AutoPeekColor[4];
        extern bool  AutoPeekGlow;
        extern bool  AutoPeekOnlyOnGround;
        extern bool  AutoPeekTeleport;
        extern float AutoPeekTeleportDelay;
        extern bool  AutoPeekReturnVelocity;
        extern bool  AutoPeekOnlyWhenMoving;
        extern float AutoPeekSpeed;
        extern bool  AutoPeekOldOriginFallback;
    }

    namespace Scripts {
        extern bool  Enabled, AutoLoadLast, AutoReloadOnChange;
        extern bool  ShowLog, ClearLogOnLoad;
        extern char  Path[260];
        extern char  SelectedScript[260];
        extern int   ReloadKey;
    }

    namespace Settings {
        extern float UIScale;
        extern bool  StreamProof;
        extern int   MenuKey, PanicKey, LanguageIndex;
    }

    namespace ESPLayout {
        enum Anchor : int {
            ANCHOR_TOP = 0, ANCHOR_BOTTOM, ANCHOR_LEFT, ANCHOR_RIGHT,
            ANCHOR_CENTER, ANCHOR_COUNT
        };
        enum Slot : int { SLOT_1 = 0, SLOT_2, SLOT_3, SLOT_4, SLOT_5 };
        struct Element {
            bool enabled = false;
            int anchor = ANCHOR_TOP;
            int slot = SLOT_1;
            float offset = 0.f, gap = 4.f;
            int fontSize = 16;
            ImU32 colorOverride = 0;
            bool shadow = true;
        };
        inline Element box = { true,  ANCHOR_CENTER, SLOT_1, 0.f, 0.f, 16, 0, true };
        inline Element health = { true,  ANCHOR_LEFT,   SLOT_1, 0.f, 10.f, 16, 0, true };
        inline Element healthBar = { true,  ANCHOR_LEFT,   SLOT_1, 0.f, 8.f, 16, 0, true };
        inline Element armorBar = { true,  ANCHOR_RIGHT,  SLOT_1, 0.f, 8.f, 16, 0, true };
        inline Element name = { true,  ANCHOR_TOP,    SLOT_1, 0.f, 4.f, 16, 0, true };
        inline Element weapon = { true,  ANCHOR_BOTTOM, SLOT_1, 0.f, 4.f, 16, 0, true };
        inline Element ammo = { false, ANCHOR_BOTTOM, SLOT_2, 0.f, 4.f, 16, 0, true };
        inline Element distance = { true,  ANCHOR_BOTTOM, SLOT_3, 0.f, 8.f, 16, 0, true };
        inline Element headDot = { false, ANCHOR_CENTER, SLOT_1, 0.f, 0.f, 16, 0, true };
        inline Element flags = { true,  ANCHOR_RIGHT,  SLOT_2, 0.f, 10.f, 16, 0, true };
        inline Element skeleton = { true,  ANCHOR_CENTER, SLOT_1, 0.f, 0.f, 16, 0, true };
    }

    // ═══════════════════════════════════════════════════════════════
    //  API
    // ═══════════════════════════════════════════════════════════════
    bool IsOpen();
    void Toggle();
    void OnMenuVisibilityChanged(bool visible);
    void Render();
    void LoadFonts(ImGuiIO& io);
    void ResetAllKeybinds();
    inline void LoadFontAwesome(ImGuiIO& io) { LoadFonts(io); }
    void ApplyStyle();
    void ApplyThemeToUI();
    void UpdateAntiOBS();
    void UpdateWindowPin();
    void PlayClick();
    void OnMenuInit();
    void RequestSplashReplay();

    namespace IconCache {
        void Load();
        ImTextureID Get(const char* filename);
    }

} // namespace Menu
