# GOAL! HD — improvements in version 1.0.5

**GOAL! Amiga PC-Port by edremix** brings the original Goal! v1.1 gameplay to standalone Windows and Android applications, with modern display, input, audio and save features.

## Graphics and display

- Optional HD presentation: two Scale2x passes prepare the original 320 × 256 image at 1280 × 1024, smoothing suitable pixel contours while retaining the original style.
- Clear, Vivid and CRT image styles. Vivid retains the revised grass colours and fine grass texture; CRT adds a subtle scanline treatment.
- Switchable original/HD graphics and an optional larger scoreboard.
- Original aspect, 4:3, 16:9, 21:9, 32:9 and fill-display modes, plus Windows borderless fullscreen by default.

Wide modes scale the original view; they do not widen the camera or reveal more of the pitch. This is image processing of original pixel artwork, rather than a complete redraw or a native HD game world. Output screenshots can be larger than the internal HD canvas.

## Teams, players and kits

- An additional European edition with 32 selected clubs; the original edition remains selectable.
- Updated player names and eight-attribute player profiles, with positional estimates and individual adjustments for selected leading players. Ratings are editorial adaptations to Goal!, not official ratings.
- Characteristic club colours and simplified home/alternate kit patterns using the six original patterns. No club crests or sponsor artwork are included.
- Sixteen international referee names. Referee behaviour parameters remain those of the original game.
- Editable/importable data packs. The supplied roster/referee research dates are 10–11 November 2026; these are not automatically updated live.

## Controls and interface

- Keyboard and compatible USB/Bluetooth gamepad support, corrected menu input and adjustable analog-stick deadzone.
- Android touch controls that can be hidden, resized, repositioned in a preview and adjusted in opacity.
- A simpler Android settings dialog with Picture, Audio & Gamepad, and Touch sections. The interface currently uses German labels.
- Native Windows and Android keyboard dialogs for human participant names. These are separate from footballer roster editing.
- Pause, volume and display options, and an original-inspired app icon.

## Stability and audio

- Fixes for sprite artefacts, flashing image regions, menu/team selection and competition progression issues, kickoff input and invalid player-rating scaling in new games.
- Corrected German string-table alignment, including referee/pitch/wind labels, side selection, quit confirmation and default participant names. The referee label now reads SCHIRI.
- Improved audio buffering and pacing. Android performs HD display processing separately from the game/audio thread to reduce stadium-sound interruptions caused by slow rendering.
- Diagnostic reports and timing/input/audio metrics for investigating remaining issues.

## Saves, installation and releases

- Five save slots per edition, each retaining its preceding backup; Android save import/export.
- Windows destination-folder selection remains visible when upgrading.
- Changing the registered Windows installation directory copies saves, backups, display settings and the data pack. Source files remain intact. Existing destination files are preserved; conflicting old files are kept under Previous-installation-data.
- A shared version 1.0.5 for the game, Windows installers and Android APKs, with English installation/setup guides and checksums.
- Only **Without-ROM** packages are distributed on this GitHub repository. Users supply both supported original SPS 1817 IPF disk images during Windows installation or Android first-launch setup. No Amiga Kickstart ROM or emulator is required.

Full competition testing, including all extra-time and penalty-shootout paths, remains ongoing. This page describes implemented features, not exhaustive hardware or competition certification.

## Screenshots

[Open the screenshot gallery](Screenshots/README.md).

These captures come from actual game execution using the HD renderer and Windows display composition, captured offscreen. They are not AI mockups. Window borders and Android touch overlays are not included.

### 16:9 — 1920 × 1080

![GOAL! HD 16:9](Screenshots/Match-HD-16x9.png)

### Ultrawide 21:9 — 2520 × 1080

![GOAL! HD 21:9](Screenshots/Match-HD-21x9.png)

### Super-ultrawide 32:9 — 3840 × 1080

![GOAL! HD 32:9](Screenshots/Action-HD-32x9.png)
