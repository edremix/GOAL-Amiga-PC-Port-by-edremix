# Changelog

## 1.0.7 Windows preview — Recomp Achievements integration

- Links the official Recomp Achievements SDK for three proposed events: first team goal, first full-match win and a win without conceding, against the computer with one human team.
- Read-only original-code hooks distinguish goals, halftime, regular finish and surrender. Live manual participation is required; external scripted/headless runs never report events.
- Save loads invalidate the current match and report save-state/Casual signals; custom data packs report Casual. No gameplay, save or configuration format changes.
- Portable ROM-free Windows preview includes the draft event list and SDK source/licence notices. The hosted list, catalog game ID and public activation are pending RecompLauncher registration/review. No public unlock or live-toast verification is claimed.
- Android remains at 1.0.6 without achievement integration. Cup/league awards, leaderboards and Beaten status are not included yet.

## 1.0.6 — RecompLauncher support

- Portable Windows x64 ZIP, containing recomplauncher.json next to the game executable; Android ARM64 APK with the existing package and signing certificate.
- Named Easy Setup inputs for both original SPS 1817 IPF discs, exact-copy validation, windowless preparation, progress/error lines and safe repeat/update/cancellation recovery.
- --data and RECOMPLAUNCHER_DATA select one managed location for imported game data, saves, settings and diagnostics. Under RecompLauncher this is recompdata/. Existing standalone paths and save/config formats are unchanged. No first-start copying of old locations is performed; use launcher save restore/import where applicable.
- Launcher settings for HD, aspect ratio, scoreboard, volume, stick deadzone, slot and team edition; known saves/reports/logs folders.
- Automatic fullscreen in RecompLauncher Big Picture mode, original behavior otherwise. No gameplay, graphics or rating changes.
