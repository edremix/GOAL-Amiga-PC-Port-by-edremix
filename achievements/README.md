# GOAL! Recomp Achievements — Windows and Android preview

The Windows 1.0.10 executable and Android ARM64 app 1.0.9 link the official SDK and report the same five stable events. Windows 1.0.7 introduced the first three; 1.0.8 added Android support. Windows 1.0.10 is the display/launcher update promoted from Preview 2; its achievement observer matches the 1.0.9 source.

| Event | Proposed achievement | Points |
| --- | --- | --- |
| `score_first_goal` | Off the Mark | 5 |
| `win_first_match` | First Victory | 10 |
| `win_clean_sheet` | Clean Sheet | 10 |
| `win_cup` | Cup Champion | 25 |
| `win_league` | League Champion | 50 |

The first three are fresh regular matches with exactly one human-controlled team against the computer. Press movement/fire during the match. Wins require both halves to have been observed and the original regular finish path; a draw, loss, surrender or halftime is not a win. Regulation/extra-time score decides these awards; a penalty-shootout victory on a tied match is not covered yet. CPU-only games, two-human matches, practice and penalties-only modes are excluded. Headless checks and external input scripts never send achievement events. The built-in menu automation only navigates to a new match and does not itself earn anything.

Loading or resuming a saved match invalidates that match for the current match awards and sends `save_loaded` plus `casual("save_state")`. A later fresh match in that session remains Casual. A loaded kickoff snapshot is treated the same way. Custom European data packs send `casual("custom_data")`. No historical achievements are inferred from a loaded score. Gameplay, original memory and save formats are unchanged.

## Cup and league rules

Exactly one human entrant is required in the competition, against computer teams. Cup Champion observes the original final winner routine, including single-leg finals, aggregate scores, away-goal rules, replays and shootouts. Play both halves of the deciding final fixture and use movement/fire yourself. A second-leg draw or defeat may still win the cup on aggregate. An unresolved draw, elimination, earlier round or simulated final does not qualify.

League Champion waits for the original completed schedule and unique first-ranked team. Every team must have played the configured number of fixtures, with consistent win/draw/loss totals and points. The human entrant must have personally completed both halves of its last fixture; that match need not be a win. Remaining computer fixtures can settle the final table afterward. One/two/four rounds and two/three points for a win are supported.

Loading an original cup/league file or a host save clears pending championship proof and marks the SDK session Casual. An unfinished competition can qualify after a newly started, personally played deciding fixture; opening an already completed bracket/table cannot unlock a championship. A final match resumed halfway through does not qualify. There are no historical awards from saves, no save-format changes and no tournament gameplay patches.

The host regression suite executes the original translated cup comparison, cup score bookkeeping, league score bookkeeping, ranking and schedule-completion routines with controlled local fixtures. These tests are not a claim of full manual cup/league playthroughs or Android device testing. Original RAM/disc data is required locally and is never shipped with the tests.

## Public activation is pending

`goal-events.draft.json` is a submission/test draft, **not an approved public set**. It now uses the assigned RecompLauncher game ID `goal-amiga-pc-port-by-edremix` and exact tested app versions `1.0.9, 1.0.10` (Android 1.0.9; Windows 1.0.10). Its proposed console value is `amiga`, which the current documented list format does not accept. We have asked in [issue #24](https://github.com/elripalda/RecompAchievements/issues/24) whether to add Amiga or allow a console-free events list. Keep the public list disabled until the schema accepts it and the hosted draft validates. The public GOAL achievements page currently has no active list; after Amiga support is accepted, replace it with this verified five-event set. No custom leaderboard is included.

Keep the event names and numeric achievement IDs stable after approval. Descriptions/points are a proposed original set, not copied from another achievement service. Versions are limited to the exact builds checked above; extend them only after checking future builds. No `retroachievements` flag is added to the launcher manifest: this is Recomp Achievements, not RetroAchievements.

## Test locally without an account

From the extracted Windows preview folder in Command Prompt:

```bat
set RL_ACH_TEST=achievements\\goal-events.draft.json
set RL_ACH_TEST_LOG=achievement-test.log
Goal-Original-Spiel.exe --quick-start
```

The SDK writes events with their achievement titles to the test log. They do not upload, give account points or create public unlocks. Start a fresh match, score, and finish a winning match; read the log afterward. Unset both variables for normal play. RecompLauncher sessions take precedence over SDK Test Mode. No windowless debug flag can override the production headless/input-script protection.

## Android ARM64

Android 1.0.9 uses the same five rules and excludes loaded matches in the same way. Update the existing de.edremix.goal app; versionCode is 109 and the existing update signing certificate is retained. The app reads the RecompLauncher RL_SESSION intent extra, validates its local TCP port/key form and passes it through JNI to the SDK. It requires a RecompLauncher Android build with achievements support. INTERNET permission is needed for this loopback connection; the game does not contact an achievement server itself.

The key is never written to preferences, saves, reports or logs. A new launcher intent is delivered to the existing activity. Changing session stops the game thread while rebinding the SDK, preserves the current game memory and invalidates that already-running match for achievements. Pause/focus behavior and the separate audio/display threads are retained. Ordinary app starts without a launcher session do not initialize achievement tracking. After leaving a game, start it again through RecompLauncher for a new session.

Physical Android gameplay, Android launcher TCP/toasts and live account synchronization have not been tested. The Java session validator, shared native owner with the real SDK, deterministic save/resume, per-field PCM and independent audio/render pipeline have been tested on the development host; these are not device tests. Cup/league rules were checked with controlled original-code fixtures on the host. Full competitions played on a physical Android device and public Beaten/account synchronization remain untested. Leaderboards remain subsequent work.
