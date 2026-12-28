# GOAL! Amiga PC-Port by edremix

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

**How to play:** use RecompLauncher Easy Setup or extract the portable Windows ZIP and run the game. Supply both original Goal! v1.1 SPS 1817 IPFs; Android asks for them on first launch. [Launcher / portable setup](Documentation/RecompLauncher.md).

Windows and Android port of Goal! v1.1 (1993) - the successor of the Kick Off Series. **This repository distributes only the Without-ROM editions. Original game disk data is not included.**

<a href="https://www.buymeacoffee.com/edremix" target="_blank"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy Me a Coffee" style="height: 60px !important;width: 217px !important;" ></a>

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/J3J51IXR7B)

## Download

Windows 1.0.10 and Android 1.0.9 include the five-event Recomp Achievements integration and save/resume eligibility checks. See [the achievement notes](achievements/README.md) for event conditions and verification limits.

Download the latest release from [Releases](../../releases/latest):

| Platform | File | Requirements |
| --- | --- | --- |
| Windows | `GOAL-v1.0.10-windows-x64.zip` | Windows 10/11, x64 |
| Android | `GOAL-v1.0.9-android-arm64.apk` | Android 7.0+, ARM64 |

## Your original game data

Both unmodified **Goal! v1.1 (1993), SPS 1817** IPF disk images are required:

- `Goal_Disk1of2.ipf`
- `Goal_Disk2of2.ipf`

RecompLauncher Easy Setup asks for each IPF separately; standalone portable Windows starts offer their own image pickers. Android asks during first-launch setup. The files are verified and imported locally. No Amiga Kickstart ROM is required. No disk images, decoded original game files or prepared game-memory snapshots are supplied as release assets.

## Features

- Original gameplay through statically recompiled game code; no Amiga emulator required.
- Keyboard and compatible USB/Bluetooth gamepad support; configurable Android touch controls.
- Original / HD presentation, Clear/Vivid/CRT styles, optional larger scoreboard, fill-display and 4:3, 16:9, 21:9 and 32:9 modes. Menus fill the display; gameplay uses the selected aspect, without extending the game camera.
- Windows borderless fullscreen by default. RecompLauncher display settings can be changed while the game is running.
- European team/player data, updated referees and editable data packs.
- Five save slots per edition, previous-save backups, and launcher-managed save backups and an optional managed data directory.
- Windows and Android participant-name entry dialogs.

## Setup guides

- [Windows installation](Documentation/Windows-Without-ROM-Installation.md) and [setup](Documentation/Windows-Without-ROM-Setup.md)
- [Android installation](Documentation/Android-Without-ROM-Installation.md) and [setup](Documentation/Android-Without-ROM-Setup.md)

The portable Windows executable is not Authenticode signed. Android uses the existing local update signing certificate. Verify downloads with `SHA256SUMS.txt`. Full competition testing remains ongoing. Report bugs with your platform, version, reproduction steps and a diagnostic report; exclude your game images and private save files.

This repository publishes the project-owned host, frontend, importer and build/code-generation tooling needed to reproduce the ports around a locally generated game kernel. The original game images, decoded game data, RAM captures, PC maps and generated game code are not published. See [Build from source](Documentation/Build-from-source.md) for the Windows 1.0.10 and Android 1.0.9 source-build boundaries and pinned inputs. Third-party decoder source and licence notices are included with the downloads. Original game rights and third-party components remain with their respective owners; no blanket open-source licence is claimed for the game.


## HD improvements and screenshots

[Detailed HD improvements](HD-Features.md) · [Screenshot gallery](Screenshots/README.md)

The gallery includes 4:3, 16:9, 21:9 and 32:9 output plus an original-graphics comparison. Wide modes stretch the original camera view; they do not reveal additional pitch area.

![GOAL! HD in 16:9](Screenshots/Match-HD-16x9.png)

![GOAL! HD in 32:9](Screenshots/Action-HD-32x9.png)
