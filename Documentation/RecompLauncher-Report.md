# RecompLauncher integration report — 1.0.6

## What was added

The root profile provides two named IPF disc inputs, verified Easy Setup, preparation progress, direct launch, display/audio/control/save-slot/team-edition settings, save backup paths and data/report folder buttons. Preparation and play use the same executable. Managed game data, saves, settings and logs use the selected data folder. Big Picture requests fullscreen. Existing standalone arguments, gameplay and save/config formats are preserved.

A portable Windows x64 ZIP replaces the installer for launcher distribution. The packaging script always puts the profile beside the executable and audits Windows and Android packages for original data. The ARM64 APK retains its package and signing identity and increases versionCode to 106. The README includes the exact theme-aware badge and a short setup guide.

## Checks and limits

The profile passed the upstream JSON Schema using Draft 7 validation. The Windows frontend was rebuilt against the existing static game kernel. Production preparation verified all seven imported files against their expected SHA-256 values. Checks covered wrong/missing discs, Unicode and spaced paths, repeat setup without discs (including stale input paths), interrupted staging cleanup, interrupted directory replacement recovery and European-edition repair using retained original data. The final extracted ZIP's executable imported both original IPFs successfully. A 3,500-frame managed headless match and a legacy-argument headless launch passed. Both real executable and production-frontend DLL checks were used; no interactive gameplay claim is made.

Source searches found no self-updater, startup update check or network download/repair path in the game or preparation code, so there is no updater to disable. The existing local European-edition patch reads shipped data and the player's imported files; it performs no network update. All manifest paths were traced to the chosen data folder; no old installation location is listed or copied on first launch.

The Android ARM64 build, 16 KB library alignment and v2/v3 signature checks passed. APK and ZIP audits exclude original IPFs, decoded original game files, snapshots, saves and live settings. Dump sizes and CRC32s are documented in Supported-Images.md, calculated from the project's original IPFs after matching its existing SHA-256 records; no unverified platform identifiers were added.

Linux/macOS builds, Proton, Steam Deck, a physical Android device and the live RecompLauncher interface were not tested. No native Linux or macOS build is provided. Headless checks do not replace interactive controller, fullscreen or audio checks.

## Remaining Recomp Standards work

- Native Linux/macOS builds: large; these would give Steam Deck and Mac players native programs rather than an untested Windows compatibility path.
- SDL controller handling and full remapping: medium; current Windows XInput/DirectInput support remains, but consistent cross-platform mappings are not implemented.
- Fully documented, commented settings defaults: small; the readable existing INI format is preserved, but not every standalone option is written out and commented.
- Default per-user data location: medium; standalone portable installs keep their documented local data folder, while launcher-managed installs use the explicit data folder. Changing the standalone default requires a separate compatibility decision.
- Recomp Achievements: large; achievements, Beaten/Mastered status and leaderboards are not implemented. See https://github.com/elripalda/RecompAchievements. No RetroAchievements support is advertised.

Additional useful work outside those standards: an Android save-door provider for launcher/cloud synchronization (medium), controller-only text entry (medium), and support for other verified Amiga image revisions/formats (medium to large). The supported original remains the two-disc Goal! v1.1 SPS 1817 IPF set; CD-console format requirements do not apply to this floppy release.

## Uncertainty and developer ownership

The public PC catalog query returned no matching repository entry, so the badge links to the RecompLauncher homepage. This integration does not claim catalog inclusion or verified platform compatibility.

A free developer account at https://recomplauncher.com/dev, signed in with GitHub, lets the owner claim this recomp. Once approved, it can show the Verified developer badge and lets the owner edit the page/art, view statistics and player reports, and make new releases reach players faster.
