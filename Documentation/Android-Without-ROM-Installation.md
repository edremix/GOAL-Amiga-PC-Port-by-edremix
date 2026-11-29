# GOAL! Amiga PC-Port by edremix

Release 1.0.5 · Android Without ROM Installation

## Installation — Android, Without-ROM

Installer: `GOAL-1.0.5-Android-Without-ROM.apk`. In these filenames, “ROM” means the original **game disk data**, not an Amiga Kickstart ROM. No Kickstart ROM or emulator is required.

Requirements: Android 7.0 / API 24 or newer on an ARM64 device. This APK contains ARM64 native libraries; 32-bit-only Android devices are not supported.

1. Copy the APK to your device and open it in your file manager.
2. If Android asks, allow that file manager to install this package.
3. Choose Install or Update. The package name and local signing certificate match the preceding development APKs, so an in-place update is supported.
4. Open GOAL! Amiga PC-Port.
5. Complete the app's **Original game data setup**: select Disk 1 IPF, then Disk 2 IPF. Android may open its system file picker for each file. The app copies temporary inputs, verifies both images, and imports the game data into its private storage.
6. Wait for the confirmation, then start a game. The original IPF files are not changed.

Android does not support this custom image-selection step inside its system APK installer. Therefore the required disk selection happens immediately on first launch as the app's setup step.

Both variants use the same Android application identity. Updating preserves private saves and settings. Uninstalling the app or clearing its storage deletes private saves and imported game data; export important saves first. Updating from the bundled variant to the variant without data may require importing the IPFs if no private imported copy exists.

## Supported original disk images

Only the exact Goal! v1.1 (1993), SPS 1817 edition used by this port is supported. Both images are required; names may differ because validation uses content hashes. Swapped selection order is accepted. A ZIP archive, a different release, an ADF conversion, or a Kickstart ROM is not an accepted substitute.

- `Goal_Disk1of2.ipf` — SHA-256 `d62f7df4b99c1cdde03d58ec48d5cc4cb26466347334f29f75e9ff3e8746ab77`
- `Goal_Disk2of2.ipf` — SHA-256 `59fa58f762ad0a6c3b1e02d53aa36be66997d655ed9cca2f0735f198cc434ed0`

The installer/app contains the recompiled game program and edition replacement patches, but no bundled original IPF images, decoded original game files or preloaded game-memory snapshots. Original data is generated solely from the selected IPFs. The importer does not invent missing disk sectors; the original edition's established sector-validity map is retained.

Next: read `Android-Without-ROM-Setup.html`. For verification scope, read `Validation.html`.
