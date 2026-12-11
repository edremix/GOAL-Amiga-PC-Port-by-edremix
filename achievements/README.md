# GOAL! Recomp Achievements — Windows preview

The 1.0.7 Windows executable links the official SDK and reports three stable events:

| Event | Proposed achievement | Points |
| --- | --- | --- |
| `score_first_goal` | Off the Mark | 5 |
| `win_first_match` | First Victory | 10 |
| `win_clean_sheet` | Clean Sheet | 10 |

These are fresh regular matches with exactly one human-controlled team against the computer. Press movement/fire during the match. Wins require both halves to have been observed and the original regular finish path; a draw, loss, surrender or halftime is not a win. Regulation/extra-time score decides these awards; a penalty-shootout victory on a tied match is not covered yet. CPU-only games, two-human matches, practice and penalties-only modes are excluded. Headless checks and external input scripts never send achievement events. The built-in menu automation only navigates to a new match and does not itself earn anything.

Loading or resuming a saved match invalidates that match for all three awards and sends `save_loaded` plus `casual("save_state")`. A later fresh match in that session remains Casual. A loaded kickoff snapshot is treated the same way. Custom European data packs send `casual("custom_data")`. No historical achievements are inferred from a loaded score. Gameplay, original memory and save formats are unchanged.

## Public activation is pending

`goal-events.draft.json` is a submission/test draft, **not an approved public set**. Its `game` field is deliberately empty: the catalog query did not find this repository and an ID must not be invented. Claim/submit the recomp at https://recomplauncher.com/dev, then use its assigned ID in the list and the Achievements/List Builder page. The SDK may omit the optional game ID in its handshake and uses the launcher's session identity. The hosted list must be assigned, reviewed and enabled before public unlocks can be promised. No custom leaderboard or Beaten award is claimed in this first three-achievement set.

Keep the event names and numeric achievement IDs stable after approval. Descriptions/points are a proposed original set, not copied from another achievement service. Versions are limited to 1.0.7; extend that only after checking future builds. No `retroachievements` flag is added to the launcher manifest: this is Recomp Achievements, not RetroAchievements.

## Test locally without an account

From the extracted Windows preview folder in Command Prompt:

```bat
set RL_ACH_TEST=achievements\goal-events.draft.json
set RL_ACH_TEST_LOG=achievement-test.log
Goal-Original-Spiel.exe --quick-start
```

The SDK writes events with their achievement titles to the test log. They do not upload, give account points or create public unlocks. Start a fresh match, score, and finish a winning match; read the log afterward. Unset both variables for normal play. RecompLauncher sessions take precedence over SDK Test Mode. No windowless debug flag can override the production headless/input-script protection.

Android integration and cup/league awards are subsequent work. Android 1.0.6 remains unchanged. Windows live-launcher toasts/account synchronization and real controller gameplay still need an end-to-end check after the hosted set is enabled.
