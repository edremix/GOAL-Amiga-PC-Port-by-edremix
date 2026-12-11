# Recomp Achievements — 1.0.8 preview

GOAL! Amiga PC-Port by edremix. Windows x64 and Android ARM64, Without-ROM editions only. Stable 1.0.6 is unchanged.

The preview links the official SDK and reports three proposed events: Off the Mark (first team goal, 5 points), First Victory (full-match win, 10 points), and Clean Sheet (win without conceding, 10 points). The event list has not been publicly assigned or approved. A catalog game ID and hosted-list review are still required; public unlocks, toasts, rankings and account synchronization are not claimed yet.

## Play and eligibility

Supply the same two original Goal! v1.1 SPS 1817 IPFs. Start a fresh regular match against the computer with exactly one human team and use movement/fire during play. A win requires both halves to have been observed and the original regular finish path; continue past the final-whistle screen. A halftime, surrender, loss or draw cannot count as a win. Practice, penalties-only, CPU-only and two-human games are excluded. A shootout win on a tied regulation/extra-time score is not included in this set.

Loading/resuming a saved match invalidates it for these three awards and marks the session Casual. A loaded kickoff snapshot is treated the same way. Custom data packs also mark the session Casual. Historical goals/results are never awarded just because a save was loaded. The built-in automatic menu start does not itself earn anything. Windows headless/external scripted runs cannot initialize achievements. Gameplay, save formats and audio/render algorithms are unchanged.

## Android

Update the existing de.edremix.goal app with GOAL-v1.0.8-android-arm64.apk. VersionCode is 108, and the previous update signing certificate is retained. Start through a RecompLauncher Android build with achievements support to supply its session. Normal standalone starts keep achievements inactive. After leaving a game, start again through RecompLauncher for a new session.

The new INTERNET permission is used by the SDK for a connection to RecompLauncher on the same phone (127.0.0.1). The game does not log in to an account or contact an achievement server itself. Session port/key input is validated and passed through JNI. It is not stored in preferences, saves, reports or logs. Changing the session while the app is already open stops the game thread while rebinding, preserves game memory, and excludes that already-running match from awards. The independent game/audio and HD display threads are retained.

## Verification and limits

- 22 shared observer checks cover goal/win eligibility and exclusions. These include synthetic positive-win fixtures; they are not interactive gameplay tests.
- The unchanged original game completed a 16,696-field, two-half 0:4 match with four computer goals and no false awards for the losing human side.
- Windows SDK Test Mode, explicit session injection, real named-pipe transport and save-state signals passed. Windows preparation, legacy startup and headless protection passed; 3,500 fields produced identical execution counters/pixels to the previous build.
- 17 Android session-validator checks passed. The Android GameSession owner compiled with the real SDK passed 3,500 fields with exactly 1,764 interleaved audio samples per field, deterministic save/resume of memory/pixels/PCM, no automated awards and safe disconnect without losing game state.
- Existing audio/display pipeline tests passed: partial writes, priming, playback-head pacing/wrap, underrun catch-up, stalled-renderer independence, concurrent frame ownership and shutdown.
- Android Java/JNI/ARM64 compilation, 16 KB alignment and APK signatures passed. The package and previous signer are retained. The final archives exclude original images, decoded original game files, snapshots, saves, keys and live settings; SDK source/notices are included.

The Android owner test runs on the Windows development host; it is not an Android device test. Physical Android launcher/TCP/toasts, live account synchronization, and interactive Windows/Android controller play are untested. No native Linux/macOS, cup/league awards, leaderboards, Beaten status, Android cloud-save provider or RetroAchievements support is added.

See achievements/README.md and the verification JSON files in the repository. Claim/submit the recomp at https://recomplauncher.com/dev, obtain its actual ID and register/review the hosted list before enabling public achievements. The draft intentionally leaves game empty until that ID exists.
