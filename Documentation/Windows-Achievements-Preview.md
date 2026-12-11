# Windows 1.0.7 — Recomp Achievements preview

This preview implements the first three proposed achievements. It is not a public achievement-set activation. Stable Windows/Android 1.0.6 remains available separately.

Read achievements/README.md in the ZIP for the exact rules and optional SDK Test Mode commands. Supply the same two SPS 1817 IPFs through the existing portable setup. Start a fresh regular match against the computer; score with the human team, win after playing both halves, and win without conceding. Continue past the original final-whistle screen to complete the match. No original data is bundled.

## Read-only original-code hooks

The original and European editions use the same verified SPS 1817 instruction boundaries:

| Original PC | Observation |
| --- | --- |
| 0x16ad2 | New match initialization invalidates prior tracking. |
| 0x16b9a | New regular match starts, scores are zero, initial period is -1. |
| 0x1a976 | Goal scoring has incremented the correct team's score; A0 identifies the credited team. |
| 0x16f7a | Regular match completion; observed both halves and finish reason/score are checked. |
| 0x16f86 | Surrender/abandonment invalidates match awards. |

The implementation validates the expected instruction bytes, global base, team pointers, exactly one human controller, monotonic score increments, both observed halves and regular finish reason. It never writes original game memory. Goals conceded do not unlock a scoring award. Tied games, halftime and surrender cannot unlock a win. Save loads discard eligibility for that match; the SDK also receives the save-state/Casual signals.

The observer is inactive outside a launcher session or explicit SDK Test Mode. The production executable cannot initialize achievements in headless mode or with an external input script, even if SDK environment variables are present. The existing built-in quick-start menu navigation still works and cannot count as manual participation.

## Verification

- 22 deterministic observer checks cover home/away wins, clean sheets, draws, losses, surrendered matches, halftime, save loads, CPU-only/two-human games, no manual participation, non-regular modes, changed controllers, invalid signatures and unobserved score changes. Positive win cases are synthetic fixtures, not a claim of interactive gameplay testing.
- The unchanged original game executed from boot through 16,696 fields, including four computer goals, halftime, the second half and regular finish at 0:4. No scoring/winning events were emitted for the losing human side.
- The real SDK passed list Test Mode for all three event names. Its real Windows named-pipe transport passed the handshake, three event messages and save-state signals. Disabled sessions sent nothing. Upstream SDK rules and reconnect/backpressure tests passed.
- Production Windows preparation and legacy startup passed. At 3,500 fields, all recorded execution counters and the rendered final image match 1.0.6 exactly. The headless production process did not create an SDK test log despite the test variables being set.
- The final ZIP has the root launcher profile, executable, draft list, SDK source and all licence notices. It excludes original IPFs, decoded original game files, snapshots, saves, keys and live settings.

Machine-readable evidence: Windows-Achievements-Verification.json and SDK-Verification.json in the repository. SDK commit: e4646fba61fe46442ccbc87c1690a74dd9b73de5. No RetroAchievements integration, native Linux/macOS build, Android achievement integration or account-synced unlock has been added or claimed.

Live RecompLauncher toasts/ranking/sync and interactive controller gameplay remain untested. Public activation is blocked on obtaining the actual catalog game ID and registering/reviewing the hosted event list. The local list deliberately leaves game empty until that ID exists. Claim/submit at https://recomplauncher.com/dev, then open its Achievements editor/List Builder. Cup/league awards, leaderboards and Beaten status will need separate rule design and validation.
