# Aimbot (Legit & Rage)

В чите есть два режима аимбота: **Legit** и **Rage (HvH)**.

## Legit Aimbot (Настройки)
Путь в меню: `Aimbot -> Legit`
- `Enabled` (bool) — включить аимбот.
- `AimKey` (int) — клавиша активации (по умолчанию 'C').
- `Fov` (float) — угол в градусах (0.5 – 180.0). Стандарт: 5.0.
- `Smooth` (float) — сглаживание (1.0 – 20.0). Чем меньше, тем резче. Стандарт: 3.0.
- `Humanize` (float) — человеческий фактор (0.0 – 1.0).
- `RCS` (float) — контроль отдачи (0.0 – 1.0).
- `HitboxHead`, `HitboxChest`, `HitboxStomach` и т.д. (bool) — выбор хитбоксов.
- `QuickStop` (bool) — быстрая остановка (Off / Full / Legit / Slowwalk).

## Rage Aimbot (HvH)
Путь в меню: `Aimbot -> Rage`
- `Enabled` (bool) — включить.
- `Silent` (bool) — невидимая наводка (без движения камеры).
- `AutoWall` (bool) — стрельба через стены.
- `Hitchance` (float) — шанс попадания (0 – 100%). Стандарт: 65.
- `MinDamage` (int) — минимальный урон для выстрела (1 – 130). Стандарт: 100.
- `HeadScale` / `BodyScale` (float) — размер зоны наведения.

⚠️ **Ограничения:** FOV > 15 — уже "rage", может быть заметно. Smooth < 2 — почти мгновенная наводка.