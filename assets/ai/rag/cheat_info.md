# Kroshik v2 — Полная документация

Kroshik v2 — это приватный чит для CS2 с меню на ImGui (клавиша INSERT). В чите нет серверных команд (sm, rtv). Всё настраивается через визуальное меню.

## 1. Aimbot (Legit & Rage)

### Legit Aimbot
- Enabled: включить аимбот.
- AimKey: клавиша (по умолчанию 'C').
- VisibleCheck: стрелять только в видимых.
- TeamCheck: не стрелять в союзников.
- Fov: угол (0.5 – 180.0). Стандарт 5.0.
- DrawFov: рисовать круг FOV.
- Smooth: сглаживание (1.0 – 20.0).
- Humanize: человеческий фактор.
- RCS: контроль отдачи.
- Hitboxes: Head, Neck, Chest, Stomach, Pelvis, Arms, Legs.
- QuickStop: быстрая остановка (Full, Legit, Slowwalk).
- DelayShot: задержка выстрела (0–200 мс).
- AutoScope: авто-зум для AWP.

### Rage Aimbot
- Enabled: включить.
- Silent: невидимая наводка.
- AutoWall: стрельба через стены.
- Hitchance: шанс попадания (0–100%).
- MinDamage: минимальный урон (1–130).
- HeadScale/BodyScale: размер зоны наведения.
- QuickStop: быстрая остановка.
- DelayShot: задержка выстрела.
- AutoScope: авто-зум.

## 2. Triggerbot
- Enabled: включить.
- TriggerKey: клавиша.
- TriggerDelay: задержка (0–200 мс).
- TriggerFov: FOV (0–20).
- CheckAmmo: проверять патроны.
- CheckWall: проверять стены.
- HoldMode: удерживать клавишу.

## 3. Visuals (ESP)

### Main
- Enabled: главный выключатель.
- TeamCheck: игнорировать союзников.
- VisibleOnly: рисовать только видимых.
- MaxDistance: дистанция (10–5000 м).
- Box, Health, Armor, Name, Weapon, Ammo, Distance, HeadDot, Skeleton.

### Box
- Style: Full, Corners, Rounded, Filled, Shadow, 3D, Neon, Dashed, Outlined, Modern.
- Thickness: толщина (0.5–5.0).
- Rounding: скругление.
- BoxFill: заливка.
- BoxGradient: градиент.
- BoxGlow: свечение.
- BoxOutline: обводка.

### Chams
- Chams: включить.
- Style: Flat, Textured, Ghost, Latex, Glass, Glow.
- ChamsVisible: видимые.
- ChamsOccluded: невидимые.
- ChamsIgnoreZ: игнорировать Z-буфер.

### Skeleton
- Enabled: включить.
- SkeletonTeam: рисовать союзникам.
- SkeletonStyle: Lines, Curves, Flat.
- SkeletonThickness: толщина.
- SkeletonGlowOn: свечение.

### Glow
- Glow: включить.
- GlowStyle: Outline, Pulse, Blinking.
- GlowThroughWalls: через стены.
- GlowBrightness: яркость (0.1–3.0).
- GlowFlash: мигание.

## 4. Movement
- BunnyHop: авто-банихоп.
- AutoStrafe: авто-стрейф.
- EdgeJump: прыжок с края (клавиша).
- Pedal: педальный стрейф.
- NadeHelper: помощник гранат.
- AutoPeek: возврат на позицию (клавиша ALT).
- ReturnSpeed: скорость возврата (150–450).
- ThirdPerson: камера от 3-го лица (клавиша F1).

## 5. Anti-Aim
- Enabled: включить.
- Pitch: Down, Up, Fake Down, Fake Up.
- YawBase: Local, Backwards, Left, Right, Spin.
- YawAdd: смещение (-180 – 180).
- Jitter: джиттер.
- Desync: рассинхронизация (0–60).
- FakeLag: задержка пакетов (0–16 тиков).
- FakeDuck: фейк-дак (клавиша LSHIFT).
- AnimBreak: ломает анимацию (локально).

## 6. Misc
- ThirdPersonDist: дистанция камеры.
- FieldOfView: FOV камеры (60–140).
- KillEffect: эффект убийства.
- HitSound: звук попадания.
- SpectatorList: список наблюдателей.
- ChatSpammer: спам в чат (Delay 700–10000 мс).
- BombHud: HUD бомбы.
- LastTickDefuse: дефуз на последнем тике.
- NoRecoil / NoSpread: отдача / разброс.
- InstantReload: мгновенная перезарядка.
- FastSwitch: быстрое переключение оружия.

## 7. World
- Rain / Snow: погода.
- NoFlash / NoSmoke: отключение эффектов.
- SkyboxChanger: смена скайбокса.
- CustomFog: туман (R, G, B, Density).
- FullBright: яркое освещение.

## 8. Profiles (Конфиги)
- SaveCurrent: сохранить текущий.
- SaveAs: сохранить как.
- ExportToClipboard: экспорт в буфер.
- ImportFromClipboard: импорт из буфера.
- Автосохранение: OnExit, OnChange, OnStartup.

## 9. AI Chat (Эта вкладка)
- Встроенный чат с моделью Qwen 2.5 (1.5B) через Ollama.
- База знаний (RAG) находится в папке `assets/ai/rag`.
- Позволяет объяснять настройки и писать скрипты (если добавить поддержку Lua).