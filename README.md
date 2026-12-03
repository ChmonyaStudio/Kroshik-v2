# Kroshik

Internal CS2 (Counter-Strike 2) mod — ESP, aim assist, movement helpers, ImGui menu.

## Disclaimer

For educational use. Violates CS2/Steam ToS. Use at your own risk. Not affiliated with Valve.

## Features

- ESP (boxes, HP/armor, optional skeleton, weapon icons, distance)
- Legit/Rage aim helpers (silent aim, FOV, smoothing, RCS)
- Movement (bhop, auto-strafe, auto-peek)
- Anti-Aim (desync, jitter, LBY breaker)
- Misc (watermark, spectator list, hitmarker, kill effects, chat spammer)
- World mods (fog, skybox, night mode, viewmodel FOV)
- Chams (stub — work in progress)
- Local AI assistant via llama.cpp (GGUF models, RAG context)

## Requirements

- Windows 10/11 x64
- Steam CS2 (latest live branch)
- Visual Studio 2022 17.8+ with C++ workload
- Inject **after** the game is fully loaded

## Build

### Prerequisites

```bash
# Clone with submodules (ImGui, MinHook)
git clone --recurse-submodules --remote-submodules https://github.com/ChmonyaStudio/Kroshik-v2.git
cd Kroshik-v2
```

### Visual Studio

1. Open `Kroshik v2.sln` (or `project/Kroshik v2.vcxproj`)
2. Select **Release | x64**
3. Build → `project/x64/Release/Kroshik v2.dll`

### CMake (optional)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CONFIGURATION_TYPES=Release
cmake --build build --config Release
```

## Inject (ExLoader)

1. Start CS2, wait until menu/map is fully loaded
2. Inject `Kroshik v2.dll` into `cs2.exe` via ExLoader
3. Press **INSERT** for menu

## Config

Configs are stored in `%APPDATA%/Kroshik/` as encrypted `.kroshik` files.  
Menu: **Config** tab → Save / Load / Create.

## Network

This build does **not** open any internet connections.  
- No telemetry, no updater, no avatar fetching  
- Local AI runs entirely offline via `llama.dll` + GGUF model  
- If you need network (e.g., cloud config sync), compile with `KROSHIK_NET=1` (disabled by default)

## Dependencies

| Library | Type | Source |
|---------|------|--------|
| ImGui | Git submodule | ocornut/imgui |
| MinHook | Git submodule | TsudaKageyu/minhook |
| nlohmann/json | Single header | nlohmann/json |
| stb_image | Single header | nothings/stb |
| nanosvg | Source copy | loco3d/nanosvg |
| llama.cpp | Runtime DLL | ggerganov/llama.cpp |
| zlib | NuGet / vcpkg | madler/zlib |

## Changelog

See [CHANGELOG.md](CHANGELOG.md)

## Support

GitHub Issues (https://github.com/ChmonyaStudio/Kroshik-v2/issues)

## Contacts
Telegram: https://t.me/kroshikv2
