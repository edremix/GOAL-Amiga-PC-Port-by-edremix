# GOAL! Amiga PC-Port by edremix

Release 1.0.10 — portable Windows edition

# RecompLauncher and portable setup

## Windows x64

Download GOAL-v1.0.10-windows-x64.zip and extract it, or let RecompLauncher install it. No administrator rights or setup installer is needed. The executable and recomplauncher.json are at the archive root.

In RecompLauncher, Easy Setup asks for Disc 1 and Disc 2: both unmodified Goal! v1.1 SPS 1817 .ipf images. Each file has its own row. The importer validates their exact SHA-256 values before using them. No Kickstart ROM or CD image is needed. The original IPFs are not modified or distributed. See Supported-Images.md for verified file sizes and hashes.

Preparation runs the same game executable with --prepare, prints progress, and exits without opening a window. Once the seven imported files are current it prints progress 1 Already built, including after an update when the original IPFs have been moved. Interrupted staging data is cleaned on the next preparation; retained decoded original data can refresh the European edition without asking for the IPFs again. Play starts the game directly. Wrong disc inputs are identified by their input ID.

RecompLauncher writes settings to recompdata/Anzeige.ini. The game reads UTF-8 and UTF-16 INI files and checks for changes while running, so aspect, HD, image style, scoreboard, volume, deadzone and save-slot changes take effect immediately. Team edition is selected at launch. Wide aspect modes stretch the gameplay view and do not extend the camera; menu screens fill the display. The image styles are Clear, Vivid and CRT. All imported data, saves, optional edited data pack and logs remain under recompdata/. Saves use the same format as earlier builds. The manifest lists only the new managed paths; it does not migrate files from an older standalone installation on first start. Restore/import your existing save through the launcher where applicable, or keep using the earlier standalone installation.

To play the portable build without RecompLauncher, run Goal-Original-Spiel.exe. On an unprepared portable copy, choose the two IPFs in its own file pickers. Its own folder holds its game-data/ and user files. An existing standalone installation using the original layout retains its old behavior. Explicit --data=PATH or RECOMPLAUNCHER_DATA relocates the imported files, saves, settings and logs together; --data wins when both are supplied.

The original in-game menus remain available through existing startup choices. The command --quick-start starts a match automatically, --classic selects original teams, --resume loads the selected save, and --headless --frames N --mute supports an offscreen check. Big Picture starts fullscreen; controller input remains gated by foreground focus.

## Android ARM64

Download GOAL-v1.0.9-android-arm64.apk and update the existing de.edremix.goal app. It keeps the project's existing signing certificate and uses versionCode 109. RecompLauncher can install/open the APK. Select the same two IPFs with the app's Android document pickers on first launch. The APK contains no game data and does not download any at first start. Android stores saves privately; its existing import/export continues to work. A RecompLauncher save-door provider is not added, so automatic Android/cloud save synchronization is not claimed.

## Scope and compatibility

There is no self-updater, update check or network download/repair path in the game or preparation step, so none can replace launcher-managed files. GDI rendering is not compatible with ReShade Looks; the profile disables them with an explanation. No mods folder is declared: Datenpaket.csv is an existing single-file data override, not a mod loader.

Windows preparation, retained-data setup, interrupted setup recovery, named input errors, managed headless startup and legacy-argument startup were tested with the production frontend. Schema validation and package audits are recorded with the release. Native Linux/macOS, Proton, Steam Deck, a physical Android device and the live RecompLauncher UI were not tested in this integration run. No native Linux or Mac build is shipped. The two PC programs named by the manifest are the same Windows executable, so no unsupported Linux-only helper is involved.
