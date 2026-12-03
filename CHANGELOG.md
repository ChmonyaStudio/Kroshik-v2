## 3.4.0 (2026-12-03) — ExLoader Ready
- **Full source restructure** for ExLoader compliance
- **Removed all network code** (httplib, WinHTTP, Discord webhooks)
- **Third-party deps** as source/submodules (ImGui, MinHook, nlohmann, stb)
- **ESP optimization**: cached world-to-screen, throttled skeleton updates
- **Local AI integration** via llama.cpp (GGUF, RAG context, streaming replies)
- **Logo loading fallback**: .ico → .svg → .png via IconCache
- **Assets cleanup**: removed 5800+ unused icon files
- **Config system**: auto-save on exit/change, ChaCha20+zlib encryption
- **Menu**: module status badges (READY/BETA/WORK/SOON), expanded Info tab
- **Build**: Release x64, /MT runtime, no external .lib/.dll in repo

## 3.3.0 (2026-10-17) — Aimbot FINAL
- CreateMoveHook v28: найден CreateMove через _ReturnAddress() → call GetUserCmd → вычисление адреса GetUserCmd по rel32
- Хук на GetUserCmd: перехват CUserCmd* и запись IN_ATTACK в m_nButtons (+0x48)
- Legit & Rage split: Rage наводится на 360° без проверки стен и Smooth, Legit плавно с Humanize и ReactionTime
- Silent Aim: запись углов в CUserCmd (+0x30) — камера не дёргается
- NoSpread / NoRecoil: обнуление m_fAccuracyPenalty и m_predictableBaseAngle каждый тик
- IN_JUMP очищается перед IN_ATTACK — прыжок больше не сбивает выстрел
- Исправлены вылеты при AUTO-BRUTE, скелет под картой, зависание при нажатии кнопки аима
- GetUserCmd хук работает 64/сек без вылетов и лагов (проверено 11+ минут в матче)

## 3.2.0 (2026-10-14) — Aimbot v30 Full Suite
- Aimbot v30: слот обновляется всегда, независимо от aimbot
- VisCheck v2: mask (m_bSpottedByMask) + raycast через IEngineTrace
- Autowall: проверка прострела стены через TraceRay с MASK_SHOT
- AutoFire: автоматический выстрел через m_nButtons (MovementServices)
- RCS: компенсация отдачи через m_predictableBaseAngle в AimPunchServices
- Triggerbot: стреляет если враг под прицелом, проверка ammo, стен, delay, hold mode
- GetBonePos: перебор 7 offsets (0x1F0..0x170) для устойчивости к патчам
- Aimbot diagnostics: логи aim.scan/aim.set/aim.vis/aim.slot/aim.slot.nf/aim.aw.fail

## 3.1.0 (2026-10-10) — Chat, Bomb & Bugfixes
- Chat Spammer: спам без открытия чата, All/Team, delay, random, multiline
- Bomb HUD: таймер до взрыва, site A/B, кто дефузит, успеет ли
- LastTickDefuse: авто-дефуз ровно к 0.0 секунде
- NoSmoke world eraser (эвристики по C4 + smoke)
- Fullbright через C_TonemapController2
- Skybox Tint + Custom Fog
- WeaponMods: NoSpread / InstantReload / FastSwitch / NoRecoil
- Исправлены LNK2005, C2712, namespace ESP, RenderBombHud

## 3.0.0 (2026-10-06) — Tactical Glass UI
- Полностью новый интерфейс в стиле Tactical Glass
- 4 цветовые темы акцента: Orange, Cyan, Purple, Mono
- Иконки Lucide вместо FontAwesome, шрифт Inter (400/500/600)
- JSON-конфиг с авто-бэкапами
- HUD-визуализатор активных биндов
- Встроенный preview справа (Visuals/Colors)
- Страница Changelog из JSON
- Performance overlay в футере и Debug

## 2.0.0 (2026-09-01) — Kroshik v2 Remaster
- Полностью переписан ESP модуль
- Добавлена система конфигов
- Улучшена производительность рендера