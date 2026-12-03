// Menu.cpp — Kroshik v5 · Aurora Glass
#include "Menu.h"
#include "MenuRender.h"
#include "MenuIcons.h"
#include "MenuLang.h"
#include "MenuNav.h"
#include "MenuAnim.h"
#include "MenuStyle.h"
#include "MenuChangelog.h"
#include "Misc.h"
#include "Config.h"
#include "Watermark.h"
#include "KeybindHUD.h"
#include "MenuPerf.h"
#include "Assets.h"
#include "TextureLoader.h"
#include "Hooks.h"
#include "Lang.h"
#include "Keybinds.h"
#include "Splash.h"
#include "Unload.h"
#include "CreateMoveHook.h"
#include "MeshPreview.h"
#include "StlPreview.h"
#include "imgui/imgui.h"
#include "AI/MenuAI.h"
#include <Windows.h>
#include <string>
#include <cstdio>
#include <cstring>

extern void Log(const char* text);

// ═══════════════════════════════════════════════════════════════
//  DEFINITIONS — все extern → определения
// ═══════════════════════════════════════════════════════════════
namespace Menu {

    float g_openAnim = 0.f;

    // Live logo slot published by the titlebar every frame. The splash intro
    // reads this to land the mark exactly on the real logo tile.
    ImVec2 g_logoScreenPos = ImVec2(0.f, 0.f);
    float  g_logoSize = 28.f;
    bool   g_logoValid = false;

    ImVec2 g_shellPos = ImVec2(0.f, 0.f);
    ImVec2 g_shellSize = ImVec2(Style::WINDOW_W_DEFAULT, Style::WINDOW_H_DEFAULT);

    namespace Layout {
        float windowW = Style::WINDOW_W_DEFAULT;
        float windowH = Style::WINDOW_H_DEFAULT;
        float sidebarW = Style::SIDEBAR_WIDTH;
        float topbarH = Style::TITLEBAR_HEIGHT;
        float footerH = Style::FOOTER_HEIGHT;
        float contentPad = Style::PAD_CONTENT;
        float rowH = Style::ROW_HEIGHT;
    }

    namespace UI {
        float bg[4] = { Style::SURFACE_BG[0], Style::SURFACE_BG[1], Style::SURFACE_BG[2], Style::SURFACE_BG[3] };
        float sidebarBg[4] = { Style::SURFACE_SIDEBAR[0], Style::SURFACE_SIDEBAR[1], Style::SURFACE_SIDEBAR[2], Style::SURFACE_SIDEBAR[3] };
        float cardBg[4] = { Style::SURFACE_CARD[0], Style::SURFACE_CARD[1], Style::SURFACE_CARD[2], Style::SURFACE_CARD[3] };
        float topbarBg[4] = { Style::SURFACE_TITLEBAR[0], Style::SURFACE_TITLEBAR[1], Style::SURFACE_TITLEBAR[2], Style::SURFACE_TITLEBAR[3] };
        float border[4] = { 1.f, 1.f, 1.f, 0.08f };

        float text[4] = { 0.937f, 0.937f, 0.949f, 1.f };
        float textDim[4] = { 0.639f, 0.639f, 0.667f, 1.f };
        float textMute[4] = { 0.396f, 0.396f, 0.427f, 1.f };

        float accent[4] = { 1.000f, 0.420f, 0.000f, 1.f };  // Orange default
        float accent2[4] = { 1.000f, 0.560f, 0.180f, 1.f };
        float accent3[4] = { 1.000f, 0.420f, 0.000f, 1.f };
        float success[4] = { 0.243f, 0.851f, 0.529f, 1.f };
        float danger[4] = { 0.949f, 0.353f, 0.353f, 1.f };
        float warn[4] = { 1.000f, 0.749f, 0.290f, 1.f };

        int   fontSize = 13;
        float windowRound = 20.f;
        float cardRound = 16.f;
        float frameRound = 10.f;

        bool  showHeader = true;
        bool  showFooter = true;
        bool  animatedOpen = true;
        bool  compactMode = false;
        bool  showPreview = true;
        float animationSpeed = 14.f;
        float contentFade = 0.16f;
        float glassAlpha = 0.85f;
        bool  glassBlur = false;
        float padding = 10.f;
        int   gridColumns = 2;
        int   theme = 0;   // Carrot (AMOLED signature)

        // ─── Custom accent ───
        bool  useCustomAccent = false;
        float customAccent[4] = { 1.000f, 0.420f, 0.102f, 1.f };
        float accentGlow[4] = { 1.000f, 0.560f, 0.240f, 1.f };

        // ─── Shell customisation ───
        float uiScale = 1.0f;
        float fontScale = 1.0f;
        float density = 1.0f;
        float sidebarWidth = Style::SIDEBAR_WIDTH;
        bool  sidebarCollapsed = false;
        bool  sidebarShowIcons = true;
        bool  sidebarShowLabels = true;
        bool  sidebarShowPinned = true;
        bool  sidebarShowSearch = true;
        bool  sidebarShowProfile = true;
        bool  showBreadcrumb = true;
        bool  showStatus = true;
        bool  showSearch = true;
        bool  showQuickActions = true;
        bool  showPageBadges = true;
        int   pageHeadingStyle = 0;     // 0 hero · 1 compact · 2 hidden
        int   titlebarStyle = 0;
        int   backgroundStyle = 0;      // 0 obsidian · 1 graphite · 2 midnight · 3 carbon
        float contentMaxWidth = 0.f;
        float previewWidth = Style::PREVIEW_WIDTH;
        float panelOpacity = 0.94f;
        float auroraIntensity = 1.0f;
        float grainIntensity = 0.55f;
        float glowIntensity = 1.0f;
        float vignetteIntensity = 0.75f;
        bool  backgroundGrid = false;
        bool  windowLocked = false;
        bool  windowPinned = false;
        bool  showTooltips = true;
        bool  showPinButtons = true;
        bool  showRecentPages = true;
        bool  showHomeHero = true;
        bool  reduceMotion = false;

        // ─── Detached sidebar ───
        int   sidebarDock = DOCK_LEFT;
        float sidebarGap = 10.f;
        bool  showDevBadges = true;

        // ─── Splash intro ───
        bool  splashEnabled = true;
        float splashDuration = 2.4f;
        float splashLogoScale = 1.0f;
        float splashGlow = 1.0f;
        float splashSpinSpeed = 1.0f;
        float splashFade = 0.35f;
        bool  splashSkipHint = true;
        bool  splashReplayRequested = false;

        bool  wmEnabled = true;
        bool  wmShowAvatar = true;
        bool  wmShowName = true;
        bool  wmShowConfig = true;
        bool  wmShowTime = true;
        bool  wmShowUptime = true;
        bool  wmShowPing = true;
        bool  wmShowServer = true;
        bool  wmShowFps = true;
        bool  wmShowSteamId = false;
        bool  wmShowFeatures = true;
        bool  wmShowBinds = false;
        float wmScale = 1.0f;
        int   wmPadding = 9;
        int   wmRounding = 10;
        bool  wmGradient = true;
        bool  wmGlow = true;
        bool  wmShimmer = true;
        float wmPosX = 10.f;
        float wmPosY = 10.f;
        int   wmAnchor = 0;
    }

    namespace AnimCfg {
        float GlobalSpeed = 1.0f;
    }

    namespace User {
        char Name[32] = "paniC";
        char Plan[32] = "Global";
        ImTextureID Avatar = 0;
        bool  AvatarLoaded = false;
        bool  ShowProfileMenu = false;
    }

    namespace Icons {
        const char* Logo = "logo.png";
        const char* Avatar = "avatar.png";
        const char* Ru = "ru.png";
        const char* En = "en.png";
        const char* Uk = "uk.png";
        const char* Tr = "tr.png";
        const char* Zh = "zh.png";
    }

    // ═══════════════════════════════════════════════════════════════
    //  FEATURE DEFAULTS
    // ═══════════════════════════════════════════════════════════════
    namespace Legit {
        bool  Enabled = false;
        bool WallCheck = true;
        int   AimKey = 'C';
        bool  AutoFire = false, VisibleCheck = true, TeamCheck = true;
        bool  SmokeCheck = false, FlashCheck = false;
        float Fov = 5.0f;
        bool  DrawFov = true;
        float FovCircleAlpha = 0.65f, FovCircleThickness = 1.5f;
        bool  DrawFovFill = true, FovRainbow = false;
        float Smooth = 3.0f, Humanize = 0.15f;
        float SmoothPitchMul = 1.3f, SmoothYawMul = 1.0f;
        float ReactionTime = 0.0f, SwitchHysteresis = 1.5f, RCS = 0.0f;
        bool  HitboxHead = true, HitboxNeck = false, HitboxChest = false;
        bool  HitboxStomach = false, HitboxPelvis = false;
        bool  HitboxArms = false, HitboxLegs = false, HitboxNearest = false;
        int   TargetMode = 0, VisibleMode = 1;
        bool  DrawTarget = true;
        float MaxDistance = 200.f, MinDistance = 1.f;
        bool  Triggerbot = false;
        int   TriggerKey = VK_MENU;
        float TriggerDelay = 40.f, TriggerFov = 3.f;
        bool  TriggerCheckAmmo = true, TriggerCheckWall = false, TriggerHoldMode = false;
        bool  FlySniperOneShot = false;
        int   FlySniperKey = VK_SPACE;
        float FlySniperCooldown = 800.f;
        bool  NoKeyRequired = false, VerboseLog = false;

        // ─── QuickStop ───
        bool  QuickStop = false;
        int   QuickStopMode = 1;
        bool  QuickStopOnAim = true;
        int   QuickStopKey = VK_MENU;
        int   QuickStopHoldMs = 80;

        // ─── DelayShot ───
        bool  DelayShot = false;
        float DelayShotMs = 50.f;
        bool  DelayShotExtrapolate = false;
        int   DelayShotTicks = 2;

        // ─── AutoScope ───
        bool  AutoScope = false;
        float AutoScopeDelayMs = 100.f;

        // ★ Silent Aim
        bool  SilentAim = false;
        int   TapDelay = 100;
    }

    namespace HvH {
        bool  Enabled = false;
        bool WallCheck = true;
        int   AimKey = VK_LBUTTON;
        bool  AutoFire = true, Silent = true, VisibleCheck = true, TeamCheck = true;
        float Fov = 180.f, Hitchance = 65.f;
        int   MinDamage = 100;
        float Smooth = 0.f;
        bool  AutoScope = false, AutoWall = true;
        float MinAutowallDmg = 35.f;
        bool  HitboxHead = true, HitboxChest = true, HitboxStomach = false;
        bool  HitboxPelvis = false, HitboxArms = false, HitboxLegs = false;
        bool  MultiPoint = true;
        float MultiPointScale = 0.55f, HeadScale = 0.55f, BodyScale = 0.55f;
        bool  AutoPeek = false, FakeDuck = false, DoubleTap = false, DelayShot = false;
        int   AutoPeekKey = VK_MENU;
        float DelayShotMs = 30.f;
        int   HistoryMode = 0;
        bool  RemoveRecoil = false, RemoveSpread = false;
        bool  DuckPeekAssist = false, QuickPeekAssist = false;
        bool  ForceBaim = false, PreferSafePoint = false, Penetration = true;
        bool  AutoPeekExt = false, FakeDuckExt = false, DoubleTapExt = false;
        bool  DelayShotExt = false, AutowallExt = true;
        int   AutoPeekExtKey = VK_MENU;
        float DelayShotMsExt = 80.0f, MinAutowallDmgExt = 35.0f;

        // ─── QuickStop ───
        bool  QuickStop = false;
        int   QuickStopMode = 1;
        bool  QuickStopOnAim = true;
        int   QuickStopKey = VK_MENU;
        int   QuickStopHoldMs = 60;

        // ─── DelayShot extras ───
        bool  DelayShotExtrapolate = false;
        int   DelayShotTicks = 1;

        // ─── AutoScope delay ───
        float AutoScopeDelayMs = 80.f;

        // ★ Silent Aim
        bool  SilentAim = false;
        int   TapDelay = 60;
    }

    namespace AntiAim {
        bool  Enabled = false;
        int   PitchMode = 0, YawBase = 0;
        float YawAdd = 0.0f, YawSpinSpeed = 15.0f;
        bool  Jitter = false;
        float JitterRange = 60.0f;
        bool  Desync = true;
        float DesyncAmount = 58.0f;
        bool  FakeLag = true;
        float FakeLagAmount = 12.0f;
        bool  FakeDuck = false;
        int   FakeDuckKey = VK_LSHIFT;
        bool  HideShots = false, OnUseOnly = false;
        // ★ AnimBreak — определения
        bool  AnimBreak = false;
        float AnimBreakCycle = 0.0f;
    }

    namespace ESP {
        bool  Enabled = false, TeamCheck = true, VisibleOnly = false;
        bool  UnlimitedDistance = true;
        float MaxDistance = 150.f;

        bool  Box = true;
        int   BoxStyle = 0;
        float BoxThickness = 1.5f, BoxRounding = 0.f;
        bool  Filled = false;
        float FillAlpha = 0.20f;
        bool  BoxFill = false;
        float BoxFillAlpha = 0.20f;
        bool  BoxGradient = false;
        bool  BoxGlow = false;
        float BoxGlowIntensity = 0.55f, BoxGlowThickness = 3.f;
        bool  BoxOutline = false;
        float BoxOutlineThickness = 1.5f;
        bool  BoxSplitByTeam = false;
        float BoxAlpha = 1.0f;
        float BoxColor[4] = { 1.00f, 0.55f, 0.20f, 1.00f };
        float BoxFillColor[4] = { 1.00f, 0.55f, 0.20f, 0.20f };
        float BoxGlowColor[4] = { 1.00f, 0.55f, 0.20f, 0.60f };
        float BoxOutlineColor[4] = { 0.00f, 0.00f, 0.00f, 1.00f };

        bool  Health = true, HealthText = false;
        int   HealthPos = 0;
        float HealthAlpha = 1.0f;
        bool  HealthGlow = false;
        float HealthGlowIntensity = 0.5f;
        float HealthColorFull[4] = { 0.34f, 0.88f, 0.54f, 1.00f };
        float HealthColorLow[4] = { 1.00f, 0.32f, 0.30f, 1.00f };
        float HealthTextColor[4] = { 1.00f, 1.00f, 1.00f, 1.00f };

        bool  Armor = true, ArmorText = false;
        int   ArmorPos = 1;
        float ArmorAlpha = 1.0f;
        bool  ArmorGlow = false;
        float ArmorGlowIntensity = 0.5f;
        float ArmorColor[4] = { 0.42f, 0.72f, 1.00f, 1.00f };
        float ArmorTextColor[4] = { 1.00f, 1.00f, 1.00f, 1.00f };

        bool  Name = true, NameBg = false;
        float NameAlpha = 1.0f;
        bool  NameGlow = false;
        float NameGlowIntensity = 0.5f;
        float NameColor[4] = { 1.00f, 1.00f, 1.00f, 1.00f };
        float NameBgColor[4] = { 0.05f, 0.05f, 0.07f, 0.70f };

        bool  Weapon = true, WeaponIcon = false;
        float WeaponAlpha = 1.0f;
        bool  WeaponGlow = false;
        float WeaponGlowIntensity = 0.5f;
        float WeaponColor[4] = { 0.90f, 0.90f, 0.95f, 1.00f };

        bool  Ammo = true;
        float AmmoAlpha = 1.0f;
        float AmmoColor[4] = { 0.86f, 0.86f, 0.90f, 1.00f };

        bool  Distance = false;
        float DistanceAlpha = 1.0f;
        bool  DistanceGlow = false;
        float DistanceGlowIntensity = 0.5f;
        float DistanceColor[4] = { 0.80f, 0.85f, 0.90f, 1.00f };

        bool  HeadDot = false;
        float HeadDotSize = 4.f, HeadDotAlpha = 1.0f;
        bool  HeadDotGlow = false;
        float HeadDotGlowIntensity = 0.5f;
        float HeadDotColor[4] = { 1.00f, 0.55f, 0.20f, 1.00f };

        bool  ShowStates = true, TeamLogo = false, OffscreenIndicator = false;

        bool  Skeleton = false, SkeletonTeam = false;
        int   SkeletonStyle = 0;
        float SkeletonThickness = 1.5f;
        bool  SkeletonName = false, SkeletonOutline = false;
        float SkeletonGlow = 0.f, SkeletonAlpha = 1.0f;
        bool  SkeletonGlowOn = false;
        float SkeletonGlowIntensity = 0.5f;
        float SkeletonColor[4] = { 1.00f, 0.55f, 0.20f, 1.00f };

        bool  Chams = false, ChamsVisible = true, ChamsOccluded = true;
        int   ChamsStyle = 0;
        bool  ChamsIgnoreZ = false, ChamsOnShot = false, ChamsBacktrack = false;
        bool  ChamsWeapon = false, ChamsArms = false, ChamsHands = false;
        float ChamsColor[4] = { 1.00f, 0.55f, 0.20f, 1.00f };
        float ChamsOccludedColor[4] = { 1.00f, 0.32f, 0.30f, 1.00f };
        float ChamsWeaponColor[4] = { 0.86f, 0.86f, 0.89f, 1.00f };
        float ChamsArmsColor[4] = { 0.86f, 0.86f, 0.89f, 1.00f };

        bool  Glow = false;
        int   GlowStyle = 0;
        float GlowColor[4] = { 1.0f, 0.55f, 0.20f, 1.0f };
        float GlowBrightness = 1.6f;
        float GlowAlpha = 1.0f;
        bool  GlowThroughWalls = true;
        int   GlowRange = 0;
        int   GlowRangeMin = 0;
        bool  GlowTeamColor = false;
        bool  GlowForceAll = true;
        bool  GlowOnVisible = true;
        bool  GlowOnOccluded = true;
        bool  GlowFlash = false;
        float GlowFlashSpeed = 2.0f;
        float GlowFlashMin = 0.2f;
        bool  GlowOutline2 = false;
        float GlowOutline2Color[4] = { 1.f, 1.f, 1.f, 1.f };
        float GlowIntensity = 0.55f;
        float GlowThickness = 3.f;

        bool  Statuses = true;
        bool  StatusFlash = true;
        bool  StatusScoped = true;
        bool  StatusDefusing = true;
        bool  StatusReloading = false;
        bool  StatusKit = true;
        bool  StatusBomb = false;
        bool  StatusBombCarrier = true;
        bool  StatusMoney = false;
        bool  StatusArmor = false;
        bool  StatusHelmet = false;
        bool  StatusPing = false;
        bool  StatusAfk = true;
        bool  StatusBot = true;
        bool  StatusAPK = true;

        float MoneyColor[4] = { 0.4f, 1.0f, 0.4f, 1.0f };
        float PingColor[4] = { 0.8f, 0.8f, 0.8f, 1.0f };
        float BotColor[4] = { 1.0f, 0.6f, 0.2f, 1.0f };

        bool  Arrows = false;
        float ArrowSize = 14.f, ArrowOffset = 30.f;
        bool  ArrowShowDistance = true;
        float ArrowColor[4] = { 1.00f, 0.55f, 0.20f, 1.00f };

        float ColorTeam[4] = { 0.42f, 0.72f, 1.00f, 1.00f };
        float ColorEnemy[4] = { 1.00f, 0.32f, 0.30f, 1.00f };
        float ColorVisible[4] = { 0.34f, 0.88f, 0.54f, 1.00f };
        float ColorOccluded[4] = { 1.00f, 0.32f, 0.30f, 1.00f };

        bool  DrawFov = false, Rainbow = false;
        float FovRadius = 90.f;
    }

    namespace World {
        bool  Enabled = false, Rain = false, Snow = false;
        bool  NoFlash = false, NoSmoke = false, NoDecals = false, NoSky = false;
        bool  SkyboxChanger = false;
        int   SkyboxSel = 0;
        float SkyboxBrightness = 1.0f;
        bool  CustomFog = false;
        float FogDensity = 0.5f, FogR = 0.5f, FogG = 0.5f, FogB = 0.7f;
        bool  FullBright = false;
        bool  NoRecoil = false;
        bool  SkyboxTint = false;
        float SkyboxTintColor[4] = { 0.5f, 0.5f, 1.0f, 1.0f };
        float FogStart = 100.f;
        float FogEnd = 5000.f;
        float FullBrightAmount = 5.0f;
    }

    namespace Misc {
        bool SpecListWatchingOnly = false;
        bool SpecListShowMode = true;
        bool  BunnyHop = false, AutoStrafe = false, EdgeJump = false;
        int   EdgeJumpKey = VK_MENU;
        float ThirdPersonDist = 0.0f, ThirdPersonHeight = 20.0f;
        int   ThirdPersonKey = VK_F1;
        float FieldOfView = 90.0f;
        bool  NadeHelper = false, NadeHelperActive = false, NadeTrajectory = false;
        float NadeThrowStrength = 1.0f;
        bool  NadeTrajectoryBounces = true, NadeTrajectoryLanding = true;
        bool  NadeShowOnlyWithNade = true;
        float NadeMarkerRadius = 12.0f, NadeHelperFov = 90.0f;
        float NadeAimMarkerDistance = 400.0f;
        bool  NadeOnlyForHeld = true;
        bool  SpectatorList = true, SpecListEnemiesOnly = false;
        int   SpecListPosX = 0, SpecListPosY = 0;
        int   SpecListWidth = 260, SpecListHeight = 0;
        float SpecListResetTimeout = 5.0f;
        bool  HitSound = false;
        int   HitSoundSel = 0;
        float HitSoundVolume = 1.0f;
        bool  KillSound = false, KillEffect = false;
        int   KillSoundSel = 0;
        char  KillSoundCustom[128] = "sounds\\1.wav";
        bool  NoRecoil = false, NoSpread = false;
        float RecoilScale = 0.0f;
        bool  InstantReload = false, FastSwitch = false;
        int   AutoStrafeMode = 0;
        bool  QuickStop = false;
        int   QuickStopKey = VK_SHIFT;
        bool  Slowwalk = false;
        int   SlowwalkKey = VK_LSHIFT;
        float SlowwalkSpeed = 0.3f;

        // ─── Chat Spammer defaults ───
        bool ChatSpammer = false;
        int  ChatTarget = 0;
        int  ChatDelay = 1500;
        bool ChatRandom = false;
        char ChatMessages[1024] = "Hello\nHello again\nthird line";
        bool  BombHud = false;
        bool  LastTickDefuse = false;
        float LastTickDefuseEps = 0.05f;
        float BombHudX = 0.f;       // 0 = авто (правый верх)
        float BombHudY = 60.f;
        float BombHudScale = 1.0f;
        bool  AutoPeek = false;
        int   AutoPeekKey = VK_MENU;             // ALT по дефолту
        bool  AutoPeekDrawCircle = true;
        float AutoPeekCircleRadius = 32.f;       // юниты (32 = ~0.8м)
        float AutoPeekCircleAlpha = 0.85f;
        float AutoPeekCircleThickness = 2.0f;
        float AutoPeekColor[4] = { 1.0f, 0.42f, 0.0f, 1.0f };  // оранжевый
        bool  AutoPeekGlow = true;
        bool  AutoPeekOnlyOnGround = true;
        bool  AutoPeekTeleport = true;
        float AutoPeekTeleportDelay = 0.f;       // 0 = мгновенно
        bool  AutoPeekReturnVelocity = true;
        bool  AutoPeekOnlyWhenMoving = true;
        float AutoPeekSpeed = 250.f;
        bool  AutoPeekOldOriginFallback = false;
        bool AutoEz = false;
        int  AutoEzDelay = 500;
        bool AutoEzOnlyHeadshot = false;
        bool AutoEzRandom = true;
        char AutoEzFilePath[260] = "C:\\kroshikv2\\assets\\data\\ez_phrazes.json";
    }

    namespace Scripts {
        bool  Enabled = false, AutoLoadLast = false, AutoReloadOnChange = false;
        bool  ShowLog = true, ClearLogOnLoad = true;
        char  Path[260] = "scripts\\";
        char  SelectedScript[260] = "";
        int   ReloadKey = VK_F5;
    }

    namespace Settings {
        float UIScale = 1.0f;
        bool  StreamProof = false;
        int   MenuKey = VK_INSERT, PanicKey = VK_END, LanguageIndex = 0;
    }

    // ═══════════════════════════════════════════════════════════════
    //  MENU STATE
    // ═══════════════════════════════════════════════════════════════
    static bool s_menuOpen = true;

    bool IsOpen() { return s_menuOpen; }

    void OnMenuVisibilityChanged(bool visible) {
        // Синхронизация input-состояния с Hooks
        Hooks::SetMenuInputActive(visible);
    }

    void Toggle() {
        s_menuOpen = !s_menuOpen;
        OnMenuVisibilityChanged(s_menuOpen);
    }

    // ═══════════════════════════════════════════════════════════════
    //  ICON CACHE
    // ═══════════════════════════════════════════════════════════════
    namespace IconCache {
        struct Icon { const char* name; ImTextureID tex; };
        static Icon s_icons[] = {
            { "logo.png", 0 }, { "ru.png", 0 }, { "en.png", 0 },
            { "uk.png",   0 }, { "tr.png", 0 }, { "zh.png", 0 },  // ★ ДОБАВЬ
        };
        static bool s_loaded = false;

        void Load() {
            if (s_loaded) return;
            s_loaded = true;
            for (auto& ico : s_icons) {
                std::string path = Assets::Path(std::string("icons\\") + ico.name);
                ico.tex = TextureLoader::LoadTexture(path.c_str());
            }
            if (!Menu::User::Avatar) {
                std::string avPath = Assets::Path(std::string("icons\\") + Menu::Icons::Avatar);
                Menu::User::Avatar = TextureLoader::LoadTexture(avPath.c_str());
                Menu::User::AvatarLoaded = (Menu::User::Avatar != 0);
            }
        }

        ImTextureID Get(const char* filename) {
            if (!filename) return 0;
            for (auto& ico : s_icons)
                if (strcmp(ico.name, filename) == 0) return ico.tex;
            return 0;
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  THEME → обновление accent в UI + ImGui Style
    // ═══════════════════════════════════════════════════════════════
    void ApplyThemeToUI() {
        const auto& pal = Style::GetPalette(UI::theme);
        for (int i = 0; i < 4; ++i) {
            UI::accent[i] = pal.accent[i];
            UI::accent2[i] = pal.accentHover[i];
            UI::accent3[i] = pal.accentDim[i];
            UI::accentGlow[i] = pal.accentGlow[i];
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  APPLY IMGUI STYLE
    // ═══════════════════════════════════════════════════════════════
    void ApplyStyle() {
        ApplyThemeToUI();

        // ── Push the live interface settings into the shared draw tokens.
        Style::g_radiusWindow = Anim::Clamp(UI::windowRound, 0.f, 28.f);
        Style::g_radiusCard = Anim::Clamp(UI::cardRound, 0.f, 24.f);
        Style::g_radiusFrame = Anim::Clamp(UI::frameRound, 0.f, 18.f);
        Style::g_uiScale = Anim::Clamp(UI::uiScale, 0.80f, 1.35f);
        Style::g_fontScale = Anim::Clamp(UI::fontScale, 0.80f, 1.30f);
        Style::g_rowHeight = Style::ROW_HEIGHT * Anim::Clamp(UI::density, 0.75f, 1.25f);
        Style::g_padCard = Anim::Clamp(UI::padding, 4.f, 24.f);
        Style::g_sidebarGap = Anim::Clamp(UI::sidebarGap, 4.f, 40.f);

        ImGuiStyle& s = ImGui::GetStyle();

        // ── Радиусы (Fluent)
        s.WindowRounding = Style::g_radiusWindow;
        s.ChildRounding = Style::g_radiusCard;
        s.FrameRounding = Style::g_radiusFrame;
        s.GrabRounding = Style::g_radiusFrame;
        s.PopupRounding = Style::g_radiusCard;
        s.ScrollbarRounding = Style::RADIUS_SMALL;
        s.TabRounding = Style::RADIUS_SMALL;

        // ── Паддинги (компактные)
        s.WindowPadding = ImVec2(0, 0);
        s.FramePadding = ImVec2(8, 4);
        s.ItemSpacing = ImVec2(6, 4 * Anim::Clamp(UI::density, 0.75f, 1.25f));
        s.ItemInnerSpacing = ImVec2(5, 4);
        s.ScrollbarSize = 6.f;
        s.GrabMinSize = 8.f;

        // ── Сглаживание и поведение
        s.AntiAliasedLines = true;
        s.AntiAliasedFill = true;
        s.WindowMenuButtonPosition = ImGuiDir_None;

        // ── Границы
        s.WindowBorderSize = 0.f;
        s.ChildBorderSize = 0.f;
        s.PopupBorderSize = 1.f;
        s.FrameBorderSize = 0.f;

        ImVec4* c = s.Colors;
        ImVec4 a(UI::accent[0], UI::accent[1], UI::accent[2], UI::accent[3]);
        ImVec4 a2(UI::accent2[0], UI::accent2[1], UI::accent2[2], UI::accent2[3]);

        // ── Окна
        c[ImGuiCol_WindowBg] = ImVec4(0, 0, 0, 0);
        c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
        c[ImGuiCol_PopupBg] = ImVec4(
            Style::SURFACE_TOOLTIP[0],
            Style::SURFACE_TOOLTIP[1],
            Style::SURFACE_TOOLTIP[2], 0.98f);
        c[ImGuiCol_Border] = ImVec4(1, 1, 1, 0.075f);
        c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);

        // ── Frame (input, slider bg)
        c[ImGuiCol_FrameBg] = ImVec4(1, 1, 1, 0.05f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(1, 1, 1, 0.09f);
        c[ImGuiCol_FrameBgActive] = ImVec4(a.x, a.y, a.z, 0.20f);

        // ── Scrollbar
        c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
        c[ImGuiCol_ScrollbarGrab] = ImVec4(1, 1, 1, 0.10f);
        c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(1, 1, 1, 0.20f);
        c[ImGuiCol_ScrollbarGrabActive] = a;

        // ── Check / Slider
        c[ImGuiCol_CheckMark] = a;
        c[ImGuiCol_SliderGrab] = a;
        c[ImGuiCol_SliderGrabActive] = a2;

        // ── Buttons
        c[ImGuiCol_Button] = ImVec4(1, 1, 1, 0.06f);
        c[ImGuiCol_ButtonHovered] = ImVec4(1, 1, 1, 0.12f);
        c[ImGuiCol_ButtonActive] = ImVec4(a.x, a.y, a.z, 0.50f);

        // ── Header (collapse, tree)
        c[ImGuiCol_Header] = ImVec4(1, 1, 1, 0.05f);
        c[ImGuiCol_HeaderHovered] = ImVec4(a.x, a.y, a.z, 0.22f);
        c[ImGuiCol_HeaderActive] = ImVec4(a.x, a.y, a.z, 0.46f);

        // ── Separator
        c[ImGuiCol_Separator] = ImVec4(1, 1, 1, 0.08f);
        c[ImGuiCol_SeparatorHovered] = ImVec4(a.x, a.y, a.z, 0.40f);
        c[ImGuiCol_SeparatorActive] = a;

        // ── Keyboard / gamepad navigation
        c[ImGuiCol_NavHighlight] = ImVec4(a.x, a.y, a.z, 0.80f);
        c[ImGuiCol_NavWindowingHighlight] = ImVec4(1, 1, 1, 0.70f);
        c[ImGuiCol_NavWindowingDimBg] = ImVec4(0.08f, 0.08f, 0.10f, 0.55f);

        // ── Text
        c[ImGuiCol_Text] = ImVec4(
            Style::TEXT_PRIMARY[0],
            Style::TEXT_PRIMARY[1],
            Style::TEXT_PRIMARY[2], 1.f);
        c[ImGuiCol_TextDisabled] = ImVec4(
            Style::TEXT_MUTED[0],
            Style::TEXT_MUTED[1],
            Style::TEXT_MUTED[2], 1.f);
        c[ImGuiCol_TextSelectedBg] = ImVec4(a.x, a.y, a.z, 0.35f);

        // ── Modal dim
        c[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.58f);

        // ── Plot (на случай если где-то используется)
        c[ImGuiCol_PlotLines] = a;
        c[ImGuiCol_PlotLinesHovered] = a2;
        c[ImGuiCol_PlotHistogram] = a;
        c[ImGuiCol_PlotHistogramHovered] = a2;
    }

    // ═══════════════════════════════════════════════════════════════
    //  LOAD FONTS
    // ═══════════════════════════════════════════════════════════════
    void LoadFonts(ImGuiIO& io) {
        Menu::Icons::LoadFonts(io);
    }

    // ═══════════════════════════════════════════════════════════════
    //  ANTI-OBS
    // ═══════════════════════════════════════════════════════════════
    void UpdateAntiOBS() {
        static bool last = false, inited = false;
        if (!inited) { last = Settings::StreamProof; inited = true; }
        if (Settings::StreamProof != last) {
            if (Hooks::hWindow)
                SetWindowDisplayAffinity(Hooks::hWindow,
                    Settings::StreamProof ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE);
            last = Settings::StreamProof;
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  CLICK SOUND (заглушка)
    // ═══════════════════════════════════════════════════════════════
    void PlayClick() {
        // TODO: подключить assets/sounds/ui_click.wav
    }

    // ═══════════════════════════════════════════════════════════════
    //  SPLASH REPLAY
    // ═══════════════════════════════════════════════════════════════
    void RequestSplashReplay() {
        UI::splashReplayRequested = true;
    }

    // ═══════════════════════════════════════════════════════════════
    //  INIT
    // ═══════════════════════════════════════════════════════════════
    void OnMenuInit() {
        static bool started = false;
        if (started) return;
        started = true;

        if (UI::splashEnabled) Splash::Start();
        Nav::Init();
        Menu::Lang::Init();
        IconCache::Load();
        Icons::LoadIcons();          // ★ SVG icon cache (was never called before)
        Watermark::Init();
        Config::Init();
        Changelog::Load();

        Keybinds::Register("aim_key", "Aim Key", "Aimbot", 'C', Keybinds::Mode::Hold);
        Keybinds::Register("trigger_key", "Trigger Key", "Aimbot", VK_MENU, Keybinds::Mode::Hold);
        Keybinds::Register("edge_jump", "Edge Jump", "Misc", VK_MENU, Keybinds::Mode::Hold);
        Keybinds::Register("third_person", "Third Person", "Misc", VK_F1, Keybinds::Mode::Toggle);
        Keybinds::Register("auto_peek", "Auto Peek", "HvH", VK_MENU, Keybinds::Mode::Hold);
        Keybinds::Register("fake_duck", "Fake Duck", "AntiAim", VK_LSHIFT, Keybinds::Mode::Hold);

        // ── Загрузка 3D модели агента
        {
            const char* objPaths[] = {
                "models\\agent.obj",
                "models\\model.obj",
                "models\\cs-agent.obj",
            };
            bool loaded = false;
            for (auto p : objPaths) {
                std::string fp = Assets::Path(p);
                if (MeshPreview::Load(fp.c_str())) {
                    Log("[Menu] OBJ model loaded");
                    loaded = true;
                    break;
                }
            }
            if (!loaded) {
                const char* stlPaths[] = {
                    "models\\agent.stl",
                    "models\\cs-agent.stl",
                };
                for (auto p : stlPaths) {
                    std::string fp = Assets::Path(p);
                    if (StlPreview::Load(fp.c_str())) {
                        Log("[Menu] STL model loaded");
                        loaded = true;
                        break;
                    }
                }
            }
            if (!loaded) {
                Log("[Menu] 3D model NOT found — using 2D mannequin");
            }
        }

        // ★ Синхронизируем input-состояние с текущим s_menuOpen
        //(по дефолту меню открыто → курсор освобождён)
        Hooks::SetMenuInputActive(s_menuOpen);

        Log("[Menu] Init done");

        // ★ AI init (async, не блокирует)
        Menu::AI::InitAsync();
        ::Misc::LoadAutoEzTemplates();
    }

    // ═══════════════════════════════════════════════════════════════
    //  RENDER
    // ═══════════════════════════════════════════════════════════════
    void Render() {
        OnMenuInit();

        Menu::Anim::g_kit.Tick();
        Menu::Anim::g_alpha = 1.f;
        Perf::Tick();
        CreateMoveHook::Tick();

        // Splash replay requested from the Appearance / Splash settings page.
        if (UI::splashReplayRequested) {
            UI::splashReplayRequested = false;
            if (UI::splashEnabled) Splash::Start();
        }

        // The splash draws with the live palette, so the style must be applied
        // first. The real menu is rendered underneath and the intro fades into
        // it, which keeps the logo landing perfectly on the titlebar slot.
        UpdateAntiOBS();
        ApplyStyle();

        const bool splashActive = Splash::IsActive();
        ImVec2 savedMousePos(0.f, 0.f);
        if (splashActive) {
            // The menu is already fully open behind the intro; block clicks on
            // the invisible controls while the overlay owns the screen.
            Menu::g_openAnim = 1.f;
            ImGuiIO& sio = ImGui::GetIO();
            savedMousePos = sio.MousePos;
            sio.MousePos = ImVec2(-FLT_MAX, -FLT_MAX);
        }


        // ★ Fallback-синхронизация input (если Toggle не был вызван,
        //   но s_menuOpen изменился через горячую клавишу в другом месте)
        {
            static bool s_lastVisible = s_menuOpen;
            if (s_lastVisible != s_menuOpen) {
                Hooks::SetMenuInputActive(s_menuOpen);
                s_lastVisible = s_menuOpen;
            }
        }

        // ── Keybinds update + HUD (единый источник)
        Keybinds::Update(Menu::Anim::g_kit.dt);

        // ── Config auto-save
        Config::TickAutoSave(Menu::Anim::g_kit.dt);

        // ── Disable ImGui debug warnings
        static bool s_ioPatched = false;
        if (!s_ioPatched) {
            s_ioPatched = true;
            ImGuiIO& io = ImGui::GetIO();
            io.ConfigDebugIsDebuggerPresent = false;
            io.ConfigDebugBeginReturnValueOnce = false;
            io.ConfigDebugBeginReturnValueLoop = false;
            io.ConfigDebugIgnoreFocusLoss = true;
            io.ConfigDebugIniSettings = false;
        }

        Menu::AI::InitAsync();   // no-op если уже инициализировано

        // ── Main body (меню)
        UIRender::Body(&s_menuOpen, Menu::Anim::g_kit.dt);

        // ── Kill effect particles
        ::Misc::UpdateKillEffects(Menu::Anim::g_kit.dt);

        // ── Keybind HUD (поверх игры)
        Keybinds::RenderHUD();

        // ── Watermark
        Watermark::ApplySettings(
            UI::wmEnabled, UI::wmShowAvatar, UI::wmShowName, UI::wmShowConfig,
            UI::wmShowTime, UI::wmShowUptime, UI::wmShowPing, UI::wmShowServer,
            UI::wmShowFps, UI::wmShowSteamId, UI::wmShowFeatures,
            UI::wmScale, UI::wmPadding, UI::wmRounding,
            UI::wmGradient, UI::wmGlow, UI::wmShimmer);
        Watermark::Update(Menu::Anim::g_kit.dt);
        Watermark::Render();
        // ── Popups/modals
        UIRender::Overlays();

        // ── Splash overlay — drawn last so it sits above the finished menu and
        //    fades away to reveal it, with the mark resting on the real logo.
        if (splashActive) {
            ImGui::GetIO().MousePos = savedMousePos;
            float dw = ImGui::GetIO().DisplaySize.x;
            float dh = ImGui::GetIO().DisplaySize.y;
            Splash::Render(dw, dh);
        }
    }
    // ═══════════════════════════════════════════════════════════════
    //  RESET KEYBINDS
    // ═══════════════════════════════════════════════════════════════
    void ResetAllKeybinds() {
        Log("[Menu] ResetAllKeybinds()");

        // ── Aimbot / Legit / HvH / AntiAim
        Legit::AimKey = 'C';
        Legit::TriggerKey = VK_MENU;
        Legit::FlySniperKey = VK_SPACE;

        HvH::AimKey = VK_LBUTTON;
        HvH::AutoPeekKey = VK_MENU;
        HvH::AutoPeekExtKey = VK_MENU;

        AntiAim::FakeDuckKey = VK_LSHIFT;

        // ── Misc
        Misc::EdgeJumpKey = VK_MENU;
        Misc::ThirdPersonKey = VK_F1;

        // ── Settings
        Settings::MenuKey = VK_INSERT;
        Settings::PanicKey = VK_END;

        // ── Scripts
        Scripts::ReloadKey = VK_F5;

        // ── Keybinds module (регистратор)
        // Перерегистрируем все с дефолтами
        Keybinds::Register("aim_key", "Aim Key", "Aimbot", 'C', Keybinds::Mode::Hold);
        Keybinds::Register("trigger_key", "Trigger Key", "Aimbot", VK_MENU, Keybinds::Mode::Hold);
        Keybinds::Register("edge_jump", "Edge Jump", "Misc", VK_MENU, Keybinds::Mode::Hold);
        Keybinds::Register("third_person", "Third Person", "Misc", VK_F1, Keybinds::Mode::Toggle);
        Keybinds::Register("auto_peek", "Auto Peek", "HvH", VK_MENU, Keybinds::Mode::Hold);
        Keybinds::Register("fake_duck", "Fake Duck", "AntiAim", VK_LSHIFT, Keybinds::Mode::Hold);

        Config::Init();
        Log("[Menu] ResetAllKeybinds done");
    }
} // namespace Menu