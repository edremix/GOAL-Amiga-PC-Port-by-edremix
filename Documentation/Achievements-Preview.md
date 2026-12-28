# GOAL! 1.0.9 — Cup and League Achievements Preview

The 1.0.9 Windows executable and Android ARM64 app link the official SDK and report five stable events. Windows 1.0.7 introduced the first three; 1.0.8 added Android support.

| Event | Proposed achievement | Points |
| --- | --- | --- |
| `score_first_goal` | Off the Mark | 5 |
| `win_first_match` | First Victory | 10 |
| `win_clean_sheet` | Clean Sheet | 10 |
| `win_cup` | Cup Champion | 25 |
| `win_league` | League Champion | 50 |
| `win_cup` | Cup Champion | 25 |
| `win_league` | League Champion | 50 |
| `win_cup` | Cup Champion | 25 |
| `win_league` | League Champion | 50 |
| `win_cup` | Cup Champion | 25 |
| `win_league` | League Champion | 50 |

The first three are fresh regular matches with exactly one human-controlled team against the computer. Press movement/fire during the match. Wins require both halves to have been observed and the original regular finish path; a draw, loss, surrender or halftime is not a win. Regulation/extra-time score decides these awards; a penalty-shootout victory on a tied match is not covered yet. CPU-only games, two-human matches, practice and penalties-only modes are excluded. Headless checks and external input scripts never send achievement events. The built-in menu automation only navigates to a new match and does not itself earn anything.

Loading or resuming a saved match invalidates that match for the current match awards and sends `save_loaded` plus `casual("save_state")`. A later fresh match in that session remains Casual. A loaded kickoff snapshot is treated the same way. Custom European data packs send `casual("custom_data")`. No historical achievements are inferred from a loaded score. Gameplay, original memory and save formats are unchanged.

## Cup and league rules in 1.0.9

Exactly one human entrant is required in the competition, against computer teams. Cup Champion observes the original final winner routine, including single-leg finals, aggregate scores, away-goal rules, replays and shootouts. Play both halves of the deciding final fixture and use movement/fire yourself. A second-leg draw or defeat may still win the cup on aggregate. An unresolved draw, elimination, earlier round or simulated final does not qualify.

League Champion waits for the original completed schedule and unique first-ranked team. Every team must have played the configured number of fixtures, with consistent win/draw/loss totals and points. The human entrant must have personally completed both halves of its last fixture; that match need not be a win. Remaining computer fixtures can settle the final table afterward. One/two/four rounds and two/three points for a win are supported.

Loading an original cup/league file or a host save clears pending championship proof and marks the SDK session Casual. An unfinished competition can qualify after a newly started, personally played deciding fixture; opening an already completed bracket/table cannot unlock a championship. A final match resumed halfway through does not qualify. There are no historical awards from saves, no save-format changes and no tournament gameplay patches.

The host regression suite executes the original translated cup comparison, cup score bookkeeping, league score bookkeeping, ranking and schedule-completion routines with controlled local fixtures. These tests are not a claim of full manual cup/league playthroughs or Android device testing. Original RAM/disc data is required locally and is never shipped with the tests.

## Public activation is pending

`goal-events.draft.json` is a submission/test draft, **not an approved public set**. Its `game` field is deliberately empty: the catalog query did not find this repository and an ID must not be invented. Claim/submit the recomp at https://recomplauncher.com/dev, then use its assigned ID in the list and the Achievements/List Builder page. The SDK may omit the optional game ID in its handshake and uses the launcher's session identity. The hosted list must be assigned, reviewed and enabled before public unlocks can be promised. No custom leaderboard is included. The two championship achievements have the standard `win` type, proposing Beaten after either championship once the hosted set is approved. This is not a claim that public Beaten/account synchronization is already active.

Keep the event names and numeric achievement IDs stable after approval. Descriptions/points are a proposed original set, not copied from another achievement service. This five-event draft is limited to 1.0.9; extend that only after checking future builds. No `retroachievements` flag is added to the launcher manifest: this is Recomp Achievements, not RetroAchievements.

## Test locally without an account

From the extracted Windows preview folder in Command Prompt:

```bat
set RL_ACH_TEST=achievements\goal-events.draft.json
set RL_ACH_TEST_LOG=achievement-test.log
Goal-Original-Spiel.exe --quick-start
```

The SDK writes events with their achievement titles to the test log. They do not upload, give account points or create public unlocks. Start a fresh match, score, and finish a winning match; read the log afterward. Unset both variables for normal play. RecompLauncher sessions take precedence over SDK Test Mode. No windowless debug flag can override the production headless/input-script protection.

## Android ARM64

Android 1.0.9 uses the same five rules and excludes loaded matches in the same way. Update the existing de.edremix.goal app; versionCode is 109 and the existing update signing certificate is retained. The app reads the RecompLauncher RL_SESSION intent extra, validates its local TCP port/key form and passes it through JNI to the SDK. It requires a RecompLauncher Android build with achievements support. INTERNET permission is needed for this loopback connection; the game does not contact an achievement server itself.

The key is never written to preferences, saves, reports or logs. A new launcher intent is delivered to the existing activity. Changing session stops the game thread while rebinding the SDK, preserves the current game memory and invalidates that already-running match for achievements. Pause/focus behavior and the separate audio/display threads are retained. Ordinary app starts without a launcher session do not initialize achievement tracking. After leaving a game, start it again through RecompLauncher for a new session.

Physical Android gameplay, Android launcher TCP/toasts and live account synchronization have not been tested. The Java session validator, shared native owner with the real SDK, deterministic save/resume, per-field PCM and independent audio/render pipeline have been tested on the development host; these are not device tests. Cup/league rules were checked with controlled original-code fixtures on the host. Full competitions played on a physical Android device and public Beaten/account synchronization remain untested. Leaderboards remain subsequent work.
