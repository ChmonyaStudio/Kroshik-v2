// OffsetsEx.hpp — ЕДИНАЯ ТОЧКА ПРАВДЫ (обновлено 25.11.2026)
#pragma once
#include <cstdint>

namespace OffsetsEx {

    // =====================================================================
    //  ГЛОБАЛЬНЫЕ УКАЗАТЕЛИ (client.dll + engine2.dll)
    // =====================================================================
    namespace Global {
        // --- Ввод / Камера ---
        constexpr uintptr_t dwCSGOInput = 0x2574560;
        constexpr uintptr_t dwViewAngles = 0x2574BE8;
        constexpr uintptr_t dwViewMatrix = 0x25643D0;
        constexpr uintptr_t dwViewRender = 0x2564D98;

        // --- Сущности / Игроки ---
        constexpr uintptr_t dwEntityList = 0x27145B0;
        constexpr uintptr_t dwGameEntitySystem = 0x27145B0;
        constexpr uintptr_t dwLocalPlayerController = 0x2536300;
        constexpr uintptr_t dwLocalPlayerPawn = 0x255EAB8;

        // --- Правила / Глобалы ---
        constexpr uintptr_t dwGameRules = 0x255E3F8;
        constexpr uintptr_t dwGlobalVars = 0x222AAD0;
        constexpr uintptr_t dwPrediction = 0x255E9C0;
        constexpr uintptr_t dwWeaponC4 = 0x24C2C00;
        constexpr uintptr_t dwPlantedC4 = 0x24C2C00; // TODO: сигнатура

        // --- Свечение ---
        constexpr uintptr_t dwGlowManager = 0x255B110;

        // --- Engine2 ---
        constexpr uintptr_t dwBuildNumber = 0x6B2D1C;
        constexpr uintptr_t dwNetworkGameClient = 0x9AFB70;
        constexpr uintptr_t dwWindowWidth = 0x9B42D0;
        constexpr uintptr_t dwWindowHeight = 0x9B42D4;
    }

    // =====================================================================
    //  NETWORK GAME CLIENT (engine2)
    // =====================================================================
    namespace NetworkGameClient {
        constexpr uintptr_t m_nClientTickCount = 0x398;
        constexpr uintptr_t m_nDeltaTick = 0x24C;
        constexpr uintptr_t m_nSignOnState = 0x230;
        constexpr uintptr_t m_nMaxClients = 0x240;
        constexpr uintptr_t m_pLocalPlayer = 0xF8;
        constexpr uintptr_t m_bIsBackgroundMap = 0x2C143F;
    }

    // =====================================================================
    //  ENTITY LIST
    // =====================================================================
    namespace EntityList {
        constexpr uintptr_t IDENTITY_SIZE = 0x70;
        constexpr uintptr_t IDENTITY_ENTITY = 0x00;
        constexpr uintptr_t IDENTITY_HANDLE = 0x10;
        constexpr int       IDENT_PER_CHUNK = 512;
        constexpr int       MAX_CHUNKS = 64;
        constexpr uintptr_t LIST_OFFSET = 0x10;
    }

    // =====================================================================
    //  C_BaseEntity
    // =====================================================================
    namespace BaseEntity {
        constexpr uintptr_t m_iMaxHealth = 0x348;
        constexpr uintptr_t m_iHealth = 0x34C;
        constexpr uintptr_t m_lifeState = 0x354;
        constexpr uintptr_t m_iTeamNum = 0x3E7;
        constexpr uintptr_t m_fFlags = 0x3F4;
        constexpr uintptr_t m_vecAbsVelocity = 0x3F8;
        constexpr uintptr_t m_vecServerVelocity = 0x404;
        constexpr uintptr_t m_vecVelocity = 0x430;
        constexpr uintptr_t m_vecBaseVelocity = 0x510;
        constexpr uintptr_t m_hGroundEntity = 0x530;
        constexpr uintptr_t m_flSimulationTime = 0x3B8;
        constexpr uintptr_t m_pGameSceneNode = 0x330;
        constexpr uintptr_t m_vecViewOffset = 0xF60;
        constexpr uintptr_t m_MoveType = 0x525;
        constexpr uintptr_t m_nActualMoveType = 0x526;
        constexpr uintptr_t m_bGravityDisabled = 0x549;
        constexpr uintptr_t m_vecAbsOrigin = 0xC8;
    }

    // =====================================================================
    //  CGameSceneNode
    // =====================================================================
    namespace GameSceneNode {
        constexpr uintptr_t m_nodeToWorld = 0x10;
        constexpr uintptr_t m_pOwner = 0x30;
        constexpr uintptr_t m_pParent = 0x38;
        constexpr uintptr_t m_pChild = 0x40;
        constexpr uintptr_t m_vecOrigin = 0x80;
        constexpr uintptr_t m_angRotation = 0xB8;
        constexpr uintptr_t m_flScale = 0xC4;
        constexpr uintptr_t m_vecAbsOrigin = 0xC8;
        constexpr uintptr_t m_angAbsRotation = 0xD4;
        constexpr uintptr_t m_flAbsScale = 0xE0;
        constexpr uintptr_t m_bDormant = 0x103;
    }

    // =====================================================================
    //  C_BaseModelEntity
    // =====================================================================
    namespace BaseModelEntity {
        constexpr uintptr_t m_nRenderMode = 0xC80;
        constexpr uintptr_t m_nRenderFX = 0xC81;
        constexpr uintptr_t m_clrRender = 0xCA0;
        constexpr uintptr_t m_Collision = 0xD30;
        constexpr uintptr_t m_Glow = 0xDE8;
        constexpr uintptr_t m_pClientAlphaProperty = 0x1040;
    }

    // =====================================================================
    //  C_BasePlayerPawn
    // =====================================================================
    namespace BasePlayerPawn {
        constexpr uintptr_t m_pWeaponServices = 0x12F0;
        constexpr uintptr_t m_pItemServices = 0x12F8;
        constexpr uintptr_t m_pAutoaimServices = 0x1300;
        constexpr uintptr_t m_pObserverServices = 0x1308;
        constexpr uintptr_t m_pWaterServices = 0x1310;
        constexpr uintptr_t m_pUseServices = 0x1318;
        constexpr uintptr_t m_pFlashlightServices = 0x1320;
        constexpr uintptr_t m_pCameraServices = 0x1328;
        constexpr uintptr_t m_pMovementServices = 0x1330;
        constexpr uintptr_t v_angle = 0x13A8;
        constexpr uintptr_t v_anglePrevious = 0x13B4;
        constexpr uintptr_t m_iHideHUD = 0x13C0;
        constexpr uintptr_t m_flDeathTime = 0x1458;
        constexpr uintptr_t m_vOldOrigin = 0x14A4;
        constexpr uintptr_t m_hController = 0x14BC;
    }

    // =====================================================================
    //  CCSPlayerController / CBasePlayerController
    // =====================================================================
    namespace PlayerController {
        constexpr uintptr_t m_nTickBase = 0x6B8;
        constexpr uintptr_t m_hPawn = 0x6BC;
        constexpr uintptr_t m_bIsHLTV = 0x6F0;
        constexpr uintptr_t m_iConnected = 0x6F4;
        constexpr uintptr_t m_iszPlayerName = 0x6FC;
        constexpr uintptr_t m_steamID = 0x788;
        constexpr uintptr_t m_bIsLocalPlayerController = 0x790;
        constexpr uintptr_t m_iDesiredFOV = 0x794;
        constexpr uintptr_t m_pInGameMoneyServices = 0x818;
        constexpr uintptr_t m_pInventoryServices = 0x820;
        constexpr uintptr_t m_pActionTrackingServices = 0x828;
        constexpr uintptr_t m_pDamageServices = 0x830;
        constexpr uintptr_t m_iPing = 0x838;
        constexpr uintptr_t m_szClan = 0x868;
        constexpr uintptr_t m_sSanitizedPlayerName = 0x878;
        constexpr uintptr_t m_sSanitizedClanTag = 0x880;
        constexpr uintptr_t m_iCompetitiveRanking = 0x8A0;
        constexpr uintptr_t m_hPlayerPawn = 0x92C;
        constexpr uintptr_t m_hObserverPawn = 0x930;
        constexpr uintptr_t m_bPawnIsAlive = 0x934;
        constexpr uintptr_t m_iPawnHealth = 0x938;
        constexpr uintptr_t m_iPawnArmor = 0x93C;
        constexpr uintptr_t m_iScore = 0x954;
        constexpr uintptr_t m_iMVPs = 0x970;
    }

    // =====================================================================
    //  OBSERVER SERVICES
    // =====================================================================
    namespace ObserverServices {
        constexpr uintptr_t m_iObserverMode = 0x48;
        constexpr uintptr_t m_hObserverTarget = 0x4C;
        constexpr uintptr_t m_iObserverLastMode = 0x50;
        constexpr uintptr_t m_bForcedObserverMode = 0x54;
        constexpr uintptr_t m_flObserverChaseDistance = 0x58;
    }

    // =====================================================================
    //  ACTION TRACKING
    // =====================================================================
    namespace ActionTracking {
        constexpr uintptr_t m_iNumRoundKills = 0x128;
        constexpr uintptr_t m_iNumRoundKillsHeadshots = 0x12C;
        constexpr uintptr_t m_flTotalRoundDamageDealt = 0x130;
    }

    // =====================================================================
    //  C_CSPlayerPawn
    // =====================================================================
    namespace CSPlayerPawn {
        constexpr uintptr_t m_pBulletServices = 0x1570;
        constexpr uintptr_t m_pHostageServices = 0x1578;
        constexpr uintptr_t m_pBuyServices = 0x1580;
        constexpr uintptr_t m_pGlowServices = 0x1588;
        constexpr uintptr_t m_pActionTrackingServices = 0x1590;
        constexpr uintptr_t m_pAimPunchServices = 0x1598;
        constexpr uintptr_t m_pDamageReactServices = 0x15A0;
        constexpr uintptr_t m_bInBuyZone = 0x15E0;
        constexpr uintptr_t m_bInBombZone = 0x15E9;
        constexpr uintptr_t m_EconGloves = 0x17A0;
        constexpr uintptr_t m_bLeftHanded = 0x1DE8;
        constexpr uintptr_t m_flViewmodelOffsetX = 0x1DF0;
        constexpr uintptr_t m_flViewmodelOffsetY = 0x1DF4;
        constexpr uintptr_t m_flViewmodelOffsetZ = 0x1DF8;
        constexpr uintptr_t m_flViewmodelFOV = 0x1DFC;
        constexpr uintptr_t m_bIsWalking = 0x1EB0;
        constexpr uintptr_t m_entitySpottedState = 0x1EB8;
        constexpr uintptr_t m_bIsScoped = 0x1ED0;
        constexpr uintptr_t m_bResumeZoom = 0x1ED1;
        constexpr uintptr_t m_bIsDefusing = 0x1ED2;
        constexpr uintptr_t m_bIsGrabbingHostage = 0x1ED3;
        constexpr uintptr_t m_iShotsFired = 0x1EE8;
        constexpr uintptr_t m_flVelocityModifier = 0x1EF0;
        constexpr uintptr_t m_bWaitForNoAttack = 0x1EF4;
        constexpr uintptr_t m_bKilledByHeadshot = 0x1EFD;
        constexpr uintptr_t m_ArmorValue = 0x1F00;
        constexpr uintptr_t m_flInterpolatedInaccuracy = 0x1F88;
        constexpr uintptr_t m_flBigHeadScale = 0x3540;
        constexpr uintptr_t m_angEyeAngles = 0x3630;
        constexpr uintptr_t m_arrOldEyeAnglesTimes = 0x36C0;
        constexpr uintptr_t m_arrOldEyeAngles = 0x36D0;
        constexpr uintptr_t m_angEyeAnglesVelocity = 0x3700;
        constexpr uintptr_t m_iIDEntIndex = 0x370C;
    }

    namespace EntitySpottedState {
        constexpr uintptr_t m_bSpotted = 0x8;
        constexpr uintptr_t m_bSpottedByMask = 0xC;
    }

    // =====================================================================
    //  AIM PUNCH
    // =====================================================================
    namespace AimPunchServices {
        constexpr uintptr_t m_predictableBaseTick = 0x48;
        constexpr uintptr_t m_predictableBaseTickInterpAmount = 0x4C;
        constexpr uintptr_t m_predictableBaseAngle = 0x50;
        constexpr uintptr_t m_predictableBaseAngleVel = 0x5C;
        constexpr uintptr_t m_unpredictableBaseTick = 0xA0;
        constexpr uintptr_t m_unpredictableBaseAngle = 0xA4;
    }

    // =====================================================================
    //  STATES
    // =====================================================================
    namespace States {
        constexpr uintptr_t m_bIsScoped = CSPlayerPawn::m_bIsScoped;
        constexpr uintptr_t m_bIsDefusing = CSPlayerPawn::m_bIsDefusing;
        constexpr uintptr_t m_ArmorValue = CSPlayerPawn::m_ArmorValue;
        constexpr uintptr_t m_bIsWalking = CSPlayerPawn::m_bIsWalking;
        constexpr uintptr_t m_flFlashBangTime = 0x14FC;
        constexpr uintptr_t m_flFlashDuration = 0x1510;
        constexpr uintptr_t m_bKilledByHeadshot = CSPlayerPawn::m_bKilledByHeadshot;
    }

    namespace ItemServices {
        constexpr uintptr_t m_bHasDefuser = 0x48;
        constexpr uintptr_t m_bHasHelmet = 0x49;
    }

    // =====================================================================
    //  MOVEMENT SERVICES
    // =====================================================================
    namespace MovementServices {
        constexpr uintptr_t m_nImpulse = 0x48;
        constexpr uintptr_t m_nButtons = 0x50;
        constexpr uintptr_t m_nQueuedButtonDownMask = 0x70;
        constexpr uintptr_t m_flCmdForwardMove = 0x1A0;
        constexpr uintptr_t m_flCmdLeftMove = 0x1A4;
        constexpr uintptr_t m_flCmdUpMove = 0x1A8;
        constexpr uintptr_t m_flMaxspeed = 0x1AC;
        constexpr uintptr_t m_flForwardMove = 0x1C0;
        constexpr uintptr_t m_flLeftMove = 0x1C4;
        constexpr uintptr_t m_flUpMove = 0x1C8;
        constexpr uintptr_t m_vecOldViewAngles = 0x240;
        constexpr uintptr_t m_bDucked = 0x408;
        constexpr uintptr_t m_flDuckAmount = 0x40C;
        constexpr uintptr_t m_flDuckSpeed = 0x410;
        constexpr uintptr_t m_bDuckOverride = 0x414;
        constexpr uintptr_t m_bDesiresDuck = 0x415;
        constexpr uintptr_t m_bDucking = 0x416;
        constexpr uintptr_t m_flDuckViewOffset = 0x41C;
        constexpr uintptr_t m_flStamina = 0x694;
        constexpr uintptr_t m_ModernJump = 0x6C8;
        constexpr uintptr_t m_nLastJumpTick = 0x700;
        constexpr uintptr_t m_flLastJumpFrac = 0x704;
        constexpr uintptr_t m_flLastJumpVelocityZ = 0x708;
        constexpr uintptr_t m_bJumpApexPending = 0x70C;
        constexpr uintptr_t m_bWasSurfing = 0x714;
    }

    // =====================================================================
    //  WEAPON SERVICES
    // =====================================================================
    namespace PlayerWeaponServices {
        constexpr uintptr_t m_hMyWeapons = 0x48;
        constexpr uintptr_t m_hActiveWeapon = 0x60;
        constexpr uintptr_t m_hLastWeapon = 0x64;
        constexpr uintptr_t m_iAmmo = 0x68;
        constexpr uintptr_t m_flNextAttack = 0xD0;
    }

    namespace Weapon {
        constexpr uintptr_t m_hActiveWeapon = 0x60;
        constexpr uintptr_t m_AttributeManager = 0x1290;
        constexpr uintptr_t m_Item = 0x50;
        constexpr uintptr_t m_iItemDefIndex = 0x1BA;
        constexpr uintptr_t m_nNextPrimaryAttackTick = 0x1918;
        constexpr uintptr_t m_flNextPrimaryAttackTickRatio = 0x191C;
        constexpr uintptr_t m_nNextSecondaryAttackTick = 0x1920;
        constexpr uintptr_t m_flNextSecondaryAttackTickRatio = 0x1924;
        constexpr uintptr_t m_iClip1 = 0x1928;
        constexpr uintptr_t m_iClip2 = 0x192C;
        constexpr uintptr_t m_pReserveAmmo = 0x1930;
        constexpr uintptr_t m_zoomLevel = 0x1F60;
        constexpr uintptr_t m_iBurstShotsRemaining = 0x1F64;
        constexpr uintptr_t m_bNeedsBoltAction = 0x1F7D;
        constexpr uintptr_t m_nRevolverCylinderIdx = 0x1F80;
    }

    // =====================================================================
    //  SKELETON / BONES
    // =====================================================================
    namespace SkeletonInstance {
        constexpr uintptr_t m_pSkeletonInstance = 0x140;
        constexpr uintptr_t m_nHitboxSet = 0x3FC;
    }

    namespace ModelState {
        constexpr uintptr_t m_modelState = 0x140;
        constexpr uintptr_t m_hModel = 0xA0;
        constexpr uintptr_t m_ModelName = 0xA8;
        constexpr uintptr_t m_MeshGroupMask = 0x208;
        constexpr uintptr_t m_boneArrayCandidates[] = { 0x80, 0x1F0, 0x1B0 };
        constexpr int       m_boneArrayCandidateCount = 3;
        constexpr uintptr_t m_modelToWorld = 0x00;
        constexpr uintptr_t BONE_STRIDE = 0x20;
        constexpr uintptr_t BONE_POS_OFFSET = 0x10;
    }

    // =====================================================================
    //  GAME RULES / GLOBAL VARS
    // =====================================================================
    namespace GameRules {
        constexpr uintptr_t m_bFreezePeriod = 0x40;
        constexpr uintptr_t m_bWarmupPeriod = 0x41;
        constexpr uintptr_t m_iFreezeTime = 0x64;
        constexpr uintptr_t m_iRoundTime = 0x68;
        constexpr uintptr_t m_fRoundStartTime = 0x70;
        constexpr uintptr_t m_totalRoundsPlayed = 0x88;
        constexpr uintptr_t m_nRoundsPlayedThisPhase = 0x8C;
        constexpr uintptr_t m_bBombPlanted = 0x8C7;
        constexpr uintptr_t m_iRoundWinStatus = 0x9AC;
        constexpr uintptr_t m_eRoundWinReason = 0x9B0;
        constexpr uintptr_t m_nRoundNumber = 0x94;
    }

    namespace GlobalVars {
        constexpr uintptr_t m_nRoundStartTime = 0x30;
        constexpr uintptr_t m_nRoundEndTime = 0x34;
        constexpr uintptr_t m_flCurTime = 0x2C;
    }

    // =====================================================================
    //  INPUT FLAGS / ENTITY FLAGS
    // =====================================================================
    namespace InputFlags {
        constexpr uint64_t IN_ATTACK = (1ULL << 0);
        constexpr uint64_t IN_JUMP = (1ULL << 1);
        constexpr uint64_t IN_DUCK = (1ULL << 2);
        constexpr uint64_t IN_FORWARD = (1ULL << 3);
        constexpr uint64_t IN_BACK = (1ULL << 4);
        constexpr uint64_t IN_USE = (1ULL << 5);
        constexpr uint64_t IN_MOVELEFT = (1ULL << 9);
        constexpr uint64_t IN_MOVERIGHT = (1ULL << 10);
        constexpr uint64_t IN_ATTACK2 = (1ULL << 11);
    }

    namespace EntityFlags {
        constexpr uint32_t FL_ONGROUND = 0x1;
    }

    namespace CreateMoveHook {
        constexpr int       VTABLE_INDEX = 5;
        constexpr uintptr_t CUserCmd_ViewAngles = 0x40;
    }

    // =====================================================================
    //  GLOW
    // =====================================================================
    namespace Glow { constexpr uintptr_t m_Glow = 0xDE8; }

    namespace GlowProperty {
        constexpr uintptr_t m_fGlowColor = 0x8;
        constexpr uintptr_t m_iGlowType = 0x30;
        constexpr uintptr_t m_iGlowTeam = 0x34;
        constexpr uintptr_t m_nGlowRange = 0x38;
        constexpr uintptr_t m_nGlowRangeMin = 0x3C;
        constexpr uintptr_t m_glowColorOverride = 0x40;
        constexpr uintptr_t m_bFlashing = 0x44;
        constexpr uintptr_t m_flGlowTime = 0x48;
        constexpr uintptr_t m_flGlowStartTime = 0x4C;
        constexpr uintptr_t m_bEligibleForScreenHighlight = 0x50;
        constexpr uintptr_t m_bGlowing = 0x51;
    }

    // =====================================================================
    //  CSPlayerPawnBase
    // =====================================================================
    namespace CSPlayerPawnBase {
        constexpr uintptr_t m_iPlayerState = 0x14E4;
        constexpr uintptr_t m_flFlashBangTime = 0x14FC;
        constexpr uintptr_t m_flFlashDuration = 0x1510;
        constexpr uintptr_t m_flLastSmokeOverlayAlpha = 0x1530;
        constexpr uintptr_t m_flLastSmokeAge = 0x1534;
        constexpr uintptr_t m_vLastSmokeOverlayColor = 0x1538;
        constexpr uintptr_t m_hOriginalController = 0x1560;
    }

    // =====================================================================
    //  SMOKE
    // =====================================================================
    namespace SmokeGrenadeProjectile {
        constexpr uintptr_t m_nSmokeEffectTickBegin = 0x1360;
        constexpr uintptr_t m_bDidSmokeEffect = 0x1364;
        constexpr uintptr_t m_nRandomSeed = 0x1368;
        constexpr uintptr_t m_vSmokeColor = 0x136C;
        constexpr uintptr_t m_vSmokeDetonationPos = 0x1378;
        constexpr uintptr_t m_VoxelFrameData = 0x1388;
        constexpr uintptr_t m_nVoxelFrameDataSize = 0x13A0;
        constexpr uintptr_t m_nVoxelUpdate = 0x13A4;
        constexpr uintptr_t m_nSmokeLightProbeRegen = 0x13A8;
        constexpr uintptr_t m_bSmokeVolumeDataReceived = 0x13A9;
        constexpr uintptr_t m_bSmokeEffectSpawned = 0x13AA;
    }

    // =====================================================================
    //  PLANTED C4
    // =====================================================================
    namespace PlantedC4 {
        constexpr uintptr_t m_bBombTicking = 0x1288;
        constexpr uintptr_t m_nBombSite = 0x128C;
        constexpr uintptr_t m_entitySpottedState = 0x1298;
        constexpr uintptr_t m_flNextBeep = 0x12B4;
        constexpr uintptr_t m_flC4Blow = 0x12B8;
        constexpr uintptr_t m_bCannotBeDefused = 0x12BC;
        constexpr uintptr_t m_bHasExploded = 0x12BD;
        constexpr uintptr_t m_flTimerLength = 0x12C0;
        constexpr uintptr_t m_bBeingDefused = 0x12C4;
        constexpr uintptr_t m_flDefuseLength = 0x12D4;
        constexpr uintptr_t m_flDefuseCountDown = 0x12D8;
        constexpr uintptr_t m_bBombDefused = 0x12DC;
        constexpr uintptr_t m_hBombDefuser = 0x12E0;
        constexpr uintptr_t m_pBombDefuser = 0x1904;
        constexpr uintptr_t m_fLastDefuseTime = 0x1908;
    }

    // =====================================================================
    //  CSGO INPUT (Thirdperson)
    // =====================================================================
    namespace CSGOInput {
        constexpr uintptr_t m_bInThirdPerson = 0x251;
        constexpr uintptr_t m_angThirdPersonAngles = 0x258;
        constexpr uintptr_t m_flThirdPersonDist = 0x260;
    }

    // =====================================================================
    //  WEAPON MODS
    // =====================================================================
    namespace WeaponMods {
        constexpr uintptr_t m_weaponMode = 0x1A40;
        constexpr uintptr_t m_flTurningInaccuracyDelta = 0x1A44;
        constexpr uintptr_t m_vecTurningInaccuracyEyeDirLast = 0x1A48;
        constexpr uintptr_t m_flTurningInaccuracy = 0x1A54;
        constexpr uintptr_t m_fAccuracyPenalty = 0x1A58;
        constexpr uintptr_t m_flLastAccuracyUpdateTime = 0x1A5C;
        constexpr uintptr_t m_fAccuracySmoothedForZoom = 0x1A60;
        constexpr uintptr_t m_iRecoilIndex = 0x1A64;
        constexpr uintptr_t m_flRecoilIndex = 0x1A68;
        constexpr uintptr_t m_bBurstMode = 0x1A6C;
        constexpr uintptr_t m_nPostponeFireReadyTicks = 0x1A74;
        constexpr uintptr_t m_flPostponeFireReadyFrac = 0x1A78;
        constexpr uintptr_t m_bInReload = 0x1A7C;
        constexpr uintptr_t m_nDeployTick = 0x1A80;
        constexpr uintptr_t m_bIsHauledBack = 0x1A90;
        constexpr uintptr_t m_bSilencerOn = 0x1A91;
        constexpr uintptr_t m_flTimeSilencerSwitchComplete = 0x1A94;
        constexpr uintptr_t m_flWeaponActionPlaybackRate = 0x1AA4;
        constexpr uintptr_t m_fLastShotTime = 0x1BA8;
        constexpr uintptr_t m_flNextClientFireBulletTime = 0x1BB0;
    }

    // =====================================================================
    //  FLASH
    // =====================================================================
    namespace Flash {
        constexpr uintptr_t m_flFlashScreenshotAlpha = 0x1500;
        constexpr uintptr_t m_flFlashOverlayAlpha = 0x1504;
        constexpr uintptr_t m_flFlashMaxAlpha = 0x150C;
    }

    // =====================================================================
    //  SPRAY DECAL
    // =====================================================================
    namespace PlayerSprayDecal {
        constexpr uintptr_t m_nUniqueID = 0x1098;
        constexpr uintptr_t m_unAccountID = 0x109C;
        constexpr uintptr_t m_rtGcTime = 0x10A4;
        constexpr uintptr_t m_nPlayer = 0x10D8;
        constexpr uintptr_t m_flCreationTime = 0x10E4;
    }

    // =====================================================================
    //  ENV SKY
    // =====================================================================
    namespace EnvSky {
        constexpr uintptr_t m_hSkyMaterial = 0x1098;
        constexpr uintptr_t m_hSkyMaterialLightOnly = 0x10A0;
        constexpr uintptr_t m_bStartDisabled = 0x10A8;
        constexpr uintptr_t m_vTintColor = 0x10AC;
        constexpr uintptr_t m_flBrightnessScale = 0x10B4;
        constexpr uintptr_t m_bEnabled = 0x10CC;
    }

    // =====================================================================
    //  ECON (SKINS)
    // =====================================================================
    namespace EconEntity {
        constexpr uintptr_t m_AttributeManager = 0x1290;
        constexpr uintptr_t m_OriginalOwnerXuidLow = 0x18A0;
        constexpr uintptr_t m_OriginalOwnerXuidHigh = 0x18A4;
        constexpr uintptr_t m_nFallbackPaintKit = 0x18A8;
        constexpr uintptr_t m_nFallbackSeed = 0x18AC;
        constexpr uintptr_t m_flFallbackWear = 0x18B0;
        constexpr uintptr_t m_nFallbackStatTrak = 0x18B4;
        constexpr uintptr_t m_bClientside = 0x18B8;
        constexpr uintptr_t m_bAttachmentDirty = 0x18E0;
        constexpr uintptr_t m_nUnloadedModelIndex = 0x18E4;
    }

    namespace EconItemView {
        constexpr uintptr_t m_iItemDefinitionIndex = 0x1BA;
        constexpr uintptr_t m_iEntityQuality = 0x1BC;
        constexpr uintptr_t m_iEntityLevel = 0x1C0;
        constexpr uintptr_t m_iItemID = 0x1C8;
        constexpr uintptr_t m_iItemIDHigh = 0x1D0;
        constexpr uintptr_t m_iItemIDLow = 0x1D4;
        constexpr uintptr_t m_iAccountID = 0x1D8;
        constexpr uintptr_t m_bInitialized = 0x1E8;
        constexpr uintptr_t m_AttributeList = 0x208;
        constexpr uintptr_t m_NetworkedDynamicAttributes = 0x280;
        constexpr uintptr_t m_szCustomName = 0x2F8;
    }

    // =====================================================================
    //  ANIMATIONSYSTEM (из animationsystem_dll.hpp)
    // =====================================================================
    namespace AnimationSystem {
        // ModelConfigAttachmentType_t
        constexpr uint32_t MODEL_CONFIG_ATTACHMENT_INVALID = 0xFFFFFFFF;
        constexpr uint32_t MODEL_CONFIG_ATTACHMENT_BONE_OR_ATTACHMENT = 0x0;
        constexpr uint32_t MODEL_CONFIG_ATTACHMENT_ROOT_RELATIVE = 0x1;
        constexpr uint32_t MODEL_CONFIG_ATTACHMENT_BONEMERGE = 0x2;
        constexpr uint32_t MODEL_CONFIG_ATTACHMENT_COUNT = 0x3;

        // BoneTransformSpace_t
        constexpr int BoneTransformSpace_Invalid = -1;
        constexpr int BoneTransformSpace_Parent = 0;
        constexpr int BoneTransformSpace_Model = 1;
        constexpr int BoneTransformSpace_World = 2;

        // AnimationType_t
        constexpr int ANIMATION_TYPE_FIXED_RATE = 0;
        constexpr int ANIMATION_TYPE_FIT_LIFETIME = 1;
        constexpr int ANIMATION_TYPE_MANUAL_FRAMES = 2;
    }
    // Глобальные алиасы для совместимости
    constexpr uintptr_t m_nNextPrimaryAttackTick = Weapon::m_nNextPrimaryAttackTick;
    constexpr uintptr_t m_flNextPrimaryAttackTickRatio = Weapon::m_flNextPrimaryAttackTickRatio;
} // namespace OffsetsEx