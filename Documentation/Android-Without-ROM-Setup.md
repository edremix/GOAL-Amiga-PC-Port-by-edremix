# GOAL! Amiga PC-Port by edremix

Release 1.0.6 · Android Without ROM Setup

## Setup and first game — Android, Without-ROM

1. Tap **Direkt spielen** (Play directly) or **Spiel automatisch starten** (Automatic game start). Original menus are available through **Originalmenüs öffnen**.
2. Move with the left touch pad; the right pad is fire. At kickoff, hold fire briefly.
3. Tap II at the upper right to pause. Android Back and gamepad Start/Select also open Pause.
4. Open **Einstellungen** (Settings). Choose aspect ratio, graphics, volume and controller deadzone.

Settings use three tabs: Bild (Picture), Ton & Gamepad (Audio and controller), and Touch. Drag the two controls in the Touch preview to position them. Size and opacity have separate sliders; Touch zurücksetzen restores the default layout. Save / Übernehmen applies the changes; Abbrechen discards them. Touch controls can be hidden for controller play; the pause button remains available. Pair a Bluetooth controller through Android before playing. Select a save slot on the launcher or in Pause; “Speichern und weiterspielen” saves without leaving the game. Save import/export uses Android's document picker.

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

Windows: F12 records a report. Android: Pause > Fehlerbericht records one and offers sharing. Keep the report when reporting a reproducible halt. Audio/device-specific behavior and the remaining test limits are listed in `Validation.html`; Release 1.0.6 is a version label, not a claim of exhaustive hardware certification.
