# GOAL! Recomp Achievements — Windows and Android preview

The 1.0.8 Windows executable and Android ARM64 app link the official SDK and report three stable events (Windows 1.0.7 was the first preview):

| Event | Proposed achievement | Points |
| --- | --- | --- |
| `score_first_goal` | Off the Mark | 5 |
| `win_first_match` | First Victory | 10 |
| `win_clean_sheet` | Clean Sheet | 10 |

These are fresh regular matches with exactly one human-controlled team against the computer. Press movement/fire during the match. Wins require both halves to have been observed and the original regular finish path; a draw, loss, surrender or halftime is not a win. Regulation/extra-time score decides these awards; a penalty-shootout victory on a tied match is not covered yet. CPU-only games, two-human matches, practice and penalties-only modes are excluded. Headless checks and external input scripts never send achievement events. The built-in menu automation only navigates to a new match and does not itself earn anything.

Loading or resuming a saved match invalidates that match for all three awards and sends `save_loaded` plus `casual("save_state")`. A later fresh match in that session remains Casual. A loaded kickoff snapshot is treated the same way. Custom European data packs send `casual("custom_data")`. No historical achievements are inferred from a loaded score. Gameplay, original memory and save formats are unchanged.

## Public activation is pending

`goal-events.draft.json` is a submission/test draft, **not an approved public set**. Its `game` field is deliberately empty: the catalog query did not find this repository and an ID must not be invented. Claim/submit the recomp at https://recomplauncher.com/dev, then use its assigned ID in the list and the Achievements/List Builder page. The SDK may omit the optional game ID in its handshake and uses the launcher's session identity. The hosted list must be assigned, reviewed and enabled before public unlocks can be promised. No custom leaderboard or Beaten award is claimed in this first three-achievement set.

Keep the event names and numeric achievement IDs stable after approval. Descriptions/points are a proposed original set, not copied from another achievement service. Versions are limited to 1.0.7 and 1.0.8; extend that only after checking future builds. No `retroachievements` flag is added to the launcher manifest: this is Recomp Achievements, not RetroAchievements.

## Test locally without an account

From the extracted Windows preview folder in Command Prompt:

```bat
set RL_ACH_TEST=achievements\goal-events.draft.json
set RL_ACH_TEST_LOG=achievement-test.log
Goal-Original-Spiel.exe --quick-start
```

The SDK writes events with their achievement titles to the test log. They do not upload, give account points or create public unlocks. Start a fresh match, score, and finish a winning match; read the log afterward. Unset both variables for normal play. RecompLauncher sessions take precedence over SDK Test Mode. No windowless debug flag can override the production headless/input-script protection.

## Android ARM64

Android 1.0.8 uses the same three rules and excludes loaded matches in the same way. Update the existing de.edremix.goal app; versionCode is 108 and the existing update signing certificate is retained. The app reads the RecompLauncher RL_SESSION intent extra, validates its local TCP port/key form and passes it through JNI to the SDK. It requires a RecompLauncher Android build with achievements support. INTERNET permission is needed for this loopback connection; the game does not contact an achievement server itself.

The key is never written to preferences, saves, reports or logs. A new launcher intent is delivered to the existing activity. Changing session stops the game thread while rebinding the SDK, preserves the current game memory and invalidates that already-running match for achievements. Pause/focus behavior and the separate audio/display threads are retained. Ordinary app starts without a launcher session do not initialize achievement tracking. After leaving a game, start it again through RecompLauncher for a new session.

Physical Android gameplay, Android launcher TCP/toasts and live account synchronization have not been tested. The Java session validator, shared native owner with the real SDK, deterministic save/resume, per-field PCM and independent audio/render pipeline have been tested on the development host; these are not device tests. Cup/league awards, leaderboards and Beaten status remain subsequent work.
