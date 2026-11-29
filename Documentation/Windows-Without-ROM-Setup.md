# GOAL! Amiga PC-Port by edremix

Release 1.0.5 · Windows Without ROM Setup

## Setup and first game — Windows, Without-ROM

1. Start **GOAL! Amiga PC-Port** from the Start menu. This selects the European-club edition.
2. Use the arrow keys to move and Space or Enter for fire/confirm. In the original menus, move the pointer to an item and press fire.
3. At kickoff, hold fire briefly to put the ball into play.
4. Press P, or Back/Select on a connected gamepad, to pause.

| Key | Action |
| --- | --- |
| F6 / F9 | Save / load the selected slot |
| F7 | Toggle prepared HD / original graphics |
| F8 | Cycle aspect ratio |
| F11 or Alt+Enter | Toggle fullscreen |
| F12 | Create a state report in `Fehlerbericht` |
| F5 | Rescan connected controllers |
| P / Back / Select | Pause |

The original 1993 edition, original menus, automatic start and saved-game resume are available as additional Start menu shortcuts. Bluetooth controllers must first be paired through Windows. XInput and compatible DirectInput devices are supported.

## Display and sound

Supported presentation modes: original, 4:3, 16:9, 21:9, 32:9, and fill display. Fill may stretch the original image. These settings rescale the original playfield; they do not extend the camera or reveal additional game-world area. HD is a 4× preparation of original pixels, not a native high-resolution remake. The larger scoreboard is optional.

Pause > Einstellungen (Settings) provides graphics, aspect ratio, volume, stick deadzone and scoreboard readability. Windows also provides fullscreen. Windows volume cycles in 25% steps. Raise the stick deadzone if an analog stick drifts. The original game runs at 50 game fields per second; display refresh timing can still differ by device.

## Save slots and backups

There are five slots for the European edition and five for the original edition. Slot 1 keeps the existing filename: `Spielstand-2026.goal` or `Spielstand.goal`. Slots 2–5 append `-2` through `-5` before `.goal`. Saving over a slot preserves its previous contents as `.goal.bak`. “Vorherige Sicherung laden” loads that previous backup. This is one previous version per slot, not an unlimited history.

Switching slots does not load them automatically. Choose Load after selecting the desired slot. On Windows, saves and `Anzeige.ini` are in the application folder. On Android, saves are private: use the launcher's import/export buttons to transfer them. An import affects the selected slot. Saves from 0.24 onward retain the same format; older saves with unsafe player values are not repaired.

## Data packs

Edit `Datenpaket.csv` on Windows, or export/import it on Android. Read `Data-Pack.html` for the format. New data applies to new games; existing saved matches keep their loaded data.

## Startup after importing images

This variant has no preloaded kickoff snapshot. Its direct-play command runs the regular automatic original-menu startup, which takes longer. Wait for the pitch before using movement or saving.

## Troubleshooting

If controls appear unresponsive at kickoff, briefly hold and release fire, then try movement. When a competition asks for multiple teams, select the required number before “Fertig” (Done). If a stick drifts, raise its deadzone. If HD causes visual or performance problems, compare with original graphics and the default aspect ratio.

Windows: F12 records a report. Android: Pause > Fehlerbericht records one and offers sharing. Keep the report when reporting a reproducible halt. Audio/device-specific behavior and the remaining test limits are listed in `Validation.html`; Release 1.0.5 is a version label, not a claim of exhaustive hardware certification.


Release 1.0.5 uses a shared version for both platforms, the Windows executable and all installers. The Windows destination folder page remains visible during upgrades. When its destination changes, Setup copies all ten save slots and their previous backups, Anzeige.ini and Datenpaket.csv from the registered previous installation. The original files stay in place. Existing destination files are retained: different source files are stored under Previous-installation-data, with numeric suffixes for further conflicts. Repeating migration skips identical copies. Migrated saves and settings are user files and are not removed by uninstall. Portable installations can specify /PREVIOUSDIR= followed by the previous folder. Points 1 and 2 (installation and Android UI checks) were confirmed OK by the user before this release; complete competition coverage remains ongoing.
