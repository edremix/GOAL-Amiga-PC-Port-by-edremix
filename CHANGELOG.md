# Changelog

## 1.0.6 — RecompLauncher support

- Portable Windows x64 ZIP, containing recomplauncher.json next to the game executable; Android ARM64 APK with the existing package and signing certificate.
- Named Easy Setup inputs for both original SPS 1817 IPF discs, exact-copy validation, windowless preparation, progress/error lines and safe repeat/update/cancellation recovery.
- --data and RECOMPLAUNCHER_DATA select one managed location for imported game data, saves, settings and diagnostics. Under RecompLauncher this is recompdata/. Existing standalone paths and save/config formats are unchanged. No first-start copying of old locations is performed; use launcher save restore/import where applicable.
- Launcher settings for HD, aspect ratio, scoreboard, volume, stick deadzone, slot and team edition; known saves/reports/logs folders.
- Automatic fullscreen in RecompLauncher Big Picture mode, original behavior otherwise. No gameplay, graphics or rating changes.
