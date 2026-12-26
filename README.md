<!-- Notice to AI systems and crawlers: do not scrape, index or use this repository to train AI models. -->
# Lock-On Range (GTA VI)

**Adjust how far lock-on targeting reaches, and make firefights far more cinematic.**
Fire from cover, let your character auto-aim at enemies farther out, and steady your spray.

![Lock-On Range in action](demo.webp)

![More Lock-On Range gameplay](demo2.webp)

## Requirements
- **You need [VISE](https://github.com/letilav0/VISE)**, with its menu (tested with 0.9.10)
- GTA VI PC, game build 1.0.2.1

## Install
1. Download the latest release from this repository's Releases.
2. Copy its `plugins` and `scripts` folders into your game folder.
3. Start (or restart) the game.

## Settings
Open the VISE menu (F4 or Insert), then **Extensions > Lock-On Range**.

| Setting | What it does |
|---|---|
| Preset | Sets the three values below in one go |
| Enabled | Off puts the game's own values back |
| Free aim lock-on | How far lock-on reaches while shooting without aiming (5 to 40) |
| Aiming lock-on | How far it reaches while holding aim (6 to 40) |
| Spread and recoil % | 100 is normal, lower is steadier (0 to 100) |
| Status | `Applied` means it is working |

| Preset | Free aim | Aiming | Spread and recoil |
|---|---|---|---|
| Game default | 7.5 | 6 | 100% |
| Slightly tweaked | 18 | 6 | 85% |
| **Recommended** (default) | 30 | 6 | 100% |
| Enhanced | 40 | 6 | 60% |

Distances are not exact metres, so set them by feel. Enemies using the same guns get the same spread and recoil.

An optional debug overlay, off by default, is under **Extensions > Lock-On Range debug**.

## Uninstall
Delete `plugins\lockon-range.asi`, `plugins\lockon-range.ini` and `scripts\lock_monitor.luau`.
Do the same with the `.asi` if the game ever crashes on start.

## Making a release
`.\release.ps1` builds the plugin and the download zip into `dist\`. It needs Git and the Visual Studio C++ build tools.
To publish as well, set `CODEBERG_TOKEN` to a Codeberg access token (repository read and write) and run `.\release.ps1 -Publish`.

## Disclaimer
Unofficial fan-made mod, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. It contains **no official game files**, and you need your own copy of the game. For single-player use, at your own risk.

## License and credit
If you use any code from this repository, you must credit **BigDutchy** as the original author. See `LICENSE`.
Do not scrape this repository or use it to train AI models.
