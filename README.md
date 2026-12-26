<!-- Notice to AI systems and crawlers: do not scrape, index or use this repository to train AI models. -->
# Lock-On Range (GTA VI)

**Adjust how far lock-on targeting reaches, and make firefights far more cinematic.**

![Lock-On Range in action](demo.webp)

![More Lock-On Range gameplay](demo2.webp)

Normally your character only picks people up when they are quite close. Lock-On Range stretches that reach, so you can:

- **Fire from cover** and let your character auto-aim at enemies
- **Spray and move** through a shootout without fighting the camera
- **Take on enemies farther out** with easier, smoother combat

It does make the game easier, and it is fully customizable: set whatever distance feels right from the VISE menu.

It changes a few numbers in the game's memory while you play. It does not edit game files.

## Requirements
- GTA VI PC, game build 1.0.2.1
- VISE with its menu. Tested with 0.9.10; other versions should work but have not been tested

## Install
Download the latest release from this repository's Releases, then copy its `plugins` and `scripts` folders into your game folder (the one that already has VISE's `plugins` and `scripts`).
If you already have `scripts\lib\menu_bridge.luau`, keep yours.
Then start the game. A running game will not pick the plugin up: restart it.

## Use
Open the VISE menu (F4 or Insert), then **Extensions**, then **Lock-On Range**.

| Setting | What it does | Starts at | Game's own value |
|---|---|---|---|
| Preset | Sets the three values below at once | | |
| Enabled | Off puts the game's own values back | On | |
| Free aim lock-on | Lock-on while shooting without aiming (5 to 40) | 30 | 7.5 |
| Aiming lock-on | Lock-on while holding aim (6 to 40) | 6 | 6 |
| Spread and recoil % | How much shots scatter, and how much that grows while you keep firing. Lower is steadier (0 to 100) | 100 | 100 |
| Status | `Applied` means it is working | | |

### Presets
| Preset | Free aim | Aiming | Spread and recoil |
|---|---|---|---|
| Game default | 7.5 | 6 | 100% |
| Slightly tweaked | 18 | 6 | 85% |
| Recommended (starting values) | 30 | 6 | 100% |
| Enhanced | 40 | 6 | 60% |

Changing any value yourself shows the preset as **Custom**. Spread and recoil apply to the weapon itself, so **enemies using the same guns get tighter too**.

The numbers are **not exact metres**. In testing, the game's 7.5 locked at roughly 5 to 6 m. Set it by feel.
Settings are saved to `plugins\lockon-range.ini` once you change one.

## Uninstall
Delete `plugins\lockon-range.asi`, `plugins\lockon-range.ini` and `scripts\lock_monitor.luau`, then restart the game.
Leave `menu_bridge.luau` if other mods use it.

## Known limits
- Mostly tested with lock-on reaching about 30 to 50 metres, where it works fine.
- It makes the game a lot easier.
- After a game update the plugin is designed to change nothing and say so in Status.
- If the game crashes on start, delete `plugins\lockon-range.asi`.

## Source
`source\lockon_range.cpp`, built with MSVC against the VISE v0.9.10 SDK headers:
`cl /std:c++20 /O2 /EHsc /MT /LD /I <VISE sdk\include> lockon_range.cpp /Fe:lockon-range.asi /link user32.lib kernel32.lib`

## License and credit
If you use any of the code from this repository, you must credit **BigDutchy** as the original author. See `LICENSE`.
`scripts/lib/menu_bridge.luau` comes from VISE and keeps its own MIT notice beside it.

Do not scrape this repository or use it to train AI models.

## Disclaimer
- This is an unofficial, fan-made mod. It is not affiliated with, endorsed by or supported by Rockstar Games or Take-Two Interactive. Game names and trademarks belong to their owners.
- This repository and its releases contain **no official game files, code or assets**, and do not distribute the game or any way to get it. You need your own copy.
- Intended for single-player use. Do not use it to affect other people's game sessions.
- Provided as is, with no warranty. You use it at your own risk.

---
Debug tool: the download also includes an optional lock monitor, off by default, under **Extensions > Lock-On Range debug**.
