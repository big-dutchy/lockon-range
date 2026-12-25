# Lock-On Range (GTA VI story mode)

Makes lock-on targeting reach people from farther away, and lets you set how far from the VISE menu.
It changes a few numbers in the game's memory while you play. It does not edit game files.

## Requirements
- GTA VI PC, game build 1.0.2.1, story mode
- VISE 0.9.10 (with its menu)

## Install
Download `LockOnRange-1.2.0.zip` from this repository's Releases, then copy its `plugins` and `scripts` folders into your game folder (the one that already has VISE's `plugins` and `scripts`).
If you already have `scripts\lib\menu_bridge.luau`, keep yours.
Then start the game. A running game will not pick the plugin up: restart it.

## Use
Open the VISE menu (F4 or Insert), then **Extensions**, then **Lock-On Range**.

| Setting | What it does | Starts at | Game's own value |
|---|---|---|---|
| Enabled | Off puts the game's own values back | On | |
| Free aim lock-on | Lock-on while shooting without aiming (5 to 40) | 30 | 7.5 |
| Aiming lock-on | Lock-on while holding aim (6 to 40) | 6 | 6 |
| Status | `Applied` means it is working | | |

The numbers are **not exact metres**. In testing, the game's 7.5 locked at roughly 5 to 6 m. Set it by feel.
Settings are saved to `plugins\lockon-range.ini` once you change one.

### Lock monitor (optional debug tool, off by default)
**Extensions > Lock-On Range debug > Lock monitor** shows on screen whether you are locked on and how far away the person is.
It only reads from the game, and writes `[lockmon]` lines to `vise.log`. You can delete `scripts\lock_monitor.luau` if you do not want it.

## Uninstall
Delete `plugins\lockon-range.asi`, `plugins\lockon-range.ini` and `scripts\lock_monitor.luau`, then restart the game.
Leave `menu_bridge.luau` if other mods use it.

## What has been tested
- Tested on one setup only, with the targeting setting on Lock-On.
- An earlier build (plugin 1.0.0) loaded, added its menu page and applied the values in game.
- **This build (plugin 1.2.0, lock monitor 2.1) has not yet been seen running.**

## Known limits
- High values may affect targeting in other ways, such as who gets picked. This has not been checked.
- After a game update the plugin is designed to change nothing and say so in Status. That has not been tried against an update.
- If the game crashes on start, delete `plugins\lockon-range.asi`.

## Source
`source\lockon_range.cpp`, built with MSVC against the VISE v0.9.10 SDK headers:
`cl /std:c++20 /O2 /EHsc /MT /LD /I <VISE sdk\include> lockon_range.cpp /Fe:lockon-range.asi /link user32.lib kernel32.lib`

## License
MIT (see `LICENSE`). `scripts/lib/menu_bridge.luau` comes from VISE and keeps its own MIT notice beside it.
