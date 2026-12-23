# Changelog

## 1.0.10 — Windows display and launcher settings

- Read and write the managed display INI as UTF-8/UTF-16, and reload changes made in RecompLauncher while the game is open.
- Add Clear, Vivid and CRT image styles while retaining the existing GDI back-buffer presentation and widescreen behavior.
- Start Windows borderless fullscreen by default, with F11/Alt+Enter to toggle and `--windowed` as an override.
- Fill the display for menu screens regardless of the aspect ratio selected for gameplay.

## 1.0.9 — Cup and league achievements preview

- Add Cup Champion and League Champion events on Windows and Android using the original final winner, ranking and completed schedule.
- Require a personally played deciding final / last league fixture; reject historical loaded results, simulated completion and multiple human entrants.
- Clear championship proof and mark Casual when loading original competition files. Keep original gameplay and save formats unchanged.
- Extend the submission draft to five events, proposing standard win-type championship achievements. Public set activation is still pending.
- Verify controlled original-code tournament fixtures, shared observer rules, SDK transport and ROM-free Windows/Android packages. No physical Android or public account-sync test is claimed.


## 1.0.8 preview — Android Recomp Achievements

- Android ARM64 uses the same three read-only match event rules as Windows. RL_SESSION is validated and passed through JNI; no session token is persisted or logged. INTERNET permission serves the local launcher connection.
- A new launcher intent rebinds the SDK with the game thread stopped, preserves the current match and excludes that already-running match from awards. Save-state/Casual and custom-data signals are shared with Windows.
- Preserves the separate Android audio/display pipeline, package ID and signing certificate; versionCode is 108. SDK source and licence notices ship in the APK.
- Windows preview metadata/SDK handshake is 1.0.8. Stable 1.0.6 is unchanged. Public set activation is still pending; physical Android and live account/toast checks are not claimed. Cup/league awards and leaderboards are not included.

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
