# Rebuilding the Windows 1.0.10 and Android 1.0.9 ports

This repository now includes the project-owned frontend, IPF import wrapper, host runtime/device models, Android Java/JNI integration, and the generic static code generator. Generated Goal! instruction code is not included. It must be generated locally from the builder's own unmodified Goal! v1.1 SPS 1817 images. Do not copy game images, decoded `master.dex` files, sector images, generated C++/objects, save states, PC/trace maps or RAM snapshots into this repository.

## Release scope

- Windows 1.0.10: borderless fullscreen by default, configurable aspect ratio and the matching RecompLauncher settings.
- Android 1.0.9: ARM64 build with the five proposed Recomp Achievements events and save/resume eligibility rules.
- The Windows and Android frontends use separate host integrations. Android's SDK session handoff and 16 KiB native library alignment are Android-only.

## Pinned components and licensing

| Component | Pin / source | Evidence and limits |
| --- | --- | --- |
| Recomp Achievements SDK | `e4646fba61fe46442ccbc87c1690a74dd9b73de5` | This is the verified local SDK checkout and the value in `Documentation/SDK-Verification-109.json`. Retain its LICENSE and the bundled rcheevos/cJSON notices. The SDK license permits use with a Game under its terms and separately restricts launcher use. |
| CAPSImg for Android | `FrodeSolheim/capsimg` commit `ed4cb0912fb1a2a0d5203111c6f6abd50d411b56` | `third_party/capsimg-tree.json` pins the full source tree. The Android build accepts this exact Git checkout or checks an unpacked source tree against the committed Git blob/tree hashes. Keep the complete SPS Decoder Library licence. It bars sale and commercial-product/activity use. |
| CAPSImg for Windows | x64 DLL in Windows 1.0.10 preview; SHA-256 `BAC2D4507CD8CAE40ACAED0D83A566310DF721C734B081F59633F32ABA2BE189` | Exact binary match confirmed against the official [FS-UAE CAPSImg 5.1.3 Windows x86-64 package](https://fs-uae.net/files/CAPSImg/Stable/5.1.3/CAPSImg_5.1.3_Windows_x86-64.zip). The ZIP SHA-256 is `1971e3ff290304dc26f9330e97fbd65fd81dde6108e75d95528cc8b719655645`; its 266,240-byte DLL has the release DLL's exact SHA-256. This establishes package origin, not the upstream source commit or exact build recipe. The Android pin has `BASEVERSION.FS` 5.1.1 and does not establish how the Windows DLL was built. |

The CAPSImg source pin does not identify the source commit or build recipe behind the Windows DLL. The decoder licence bars sale and commercial-product/activity use. Its FAQ explicitly treats donation requests for CAPSImg porting work as commercial use. Since the project README currently includes donation links, compatibility of the public presentation with those terms has not been cleared with the rights holder. Do not describe the licensing review as complete or the package as legally cleared.

## Local input preparation

1. Keep the two original files `Goal_Disk1of2.ipf` and `Goal_Disk2of2.ipf` in a private working folder. They are never downloaded by these build scripts.
2. Build or provide the CAPSImg decoder for the target platform. For Android, check out the exact pin above and retain the complete source archive and `LICENCE.txt`. For Windows, the tested 5.1.3-master DLL is identified above, but its source commit and build recipe remain unverified.
3. Use the private source-generation importer to validate and decode both local images without applying the release edition patch. Build it in an x64 Visual Studio Developer PowerShell with `cl /nologo /std:c++17 /EHsc /Iintegration/shared tools/import_original_for_patch.cpp /Fe:D:\goal-private\Import-Original-For-Patch.exe`, then run `D:\goal-private\Import-Original-For-Patch.exe D:\goal-private\Goal_Disk1of2.ipf D:\goal-private\Goal_Disk2of2.ipf D:\goal-private\capsimg.dll D:\goal-private\imported`. The five decoded base files must stay private.
4. Recreate the European edition without adding game data to the repository. The public roster snapshot is dated 2026-11-10; player profiles are editorial estimates. First extract the nine TMS files from your private imported disk, then generate the private edited disk and CSV:

   ```powershell
   python tools/data/extract_tms.py `
     --disk1 D:\goal-private\imported\original\sector-images\disk1.adf `
     --out D:\goal-private\imported\original\disk1
   python tools/data/generate_european_edition.py `
     --original-dir D:\goal-private\imported\original `
     --out D:\goal-private\modern
   python tools/data/generate_referee_master.py `
     --master D:\goal-private\imported\original\disk1\master.dex `
     --out D:\goal-private\modern\master.dex
   python tools/data/write_data_pack.py `
     --edition-dir D:\goal-private\modern `
     --output D:\goal-private\modern\Datenpaket.csv
   ```

   The generated CSV matches `defaults/Datenpaket.csv`. Compile the patch writer from an x64 Visual Studio Developer PowerShell:

   ```powershell
   cl /nologo /std:c++17 /EHsc /Iintegration/windows tools/make_edition_patch.cpp /Fe:D:\goal-private\Make-Goal-Edition-Patch.exe
   ```

   Then run:

   ```powershell
   D:\goal-private\Make-Goal-Edition-Patch.exe `
     D:\goal-private\imported\original\disk1\master.dex `
     D:\goal-private\imported\original\sector-images\disk1.adf `
     D:\goal-private\modern\master.dex `
     D:\goal-private\modern\disk1.adf `
     D:\goal-private\modern\edition.patch
   ```

   The generator uses only your private imported files, the public roster snapshot and the public scripts. It writes the binary patch locally; do not commit generated disk images, master files, sector data or the patch.
5. Install `tools/codegen/requirements.txt`, create the local missing-sector report with `tools/codegen/missing_sector_report.py`, then run `tools/codegen/discover_startup.py` against your private imported program and disk payloads. Review the candidate PCs and repeat discovery with the local input scenarios required by your intended build. Generate `full.cpp` with `tools/generate_local_kernel.py`. Keep the PC map, instruction snapshots, generated C++, all intermediate RAM images, and compiled kernel objects outside the checkout. The generator is deterministic for the supplied local program, map, snapshots and pinned Capstone version; a short startup trace is not a full-game code coverage claim.

## Windows frontend build

Use an x64 Visual Studio Developer PowerShell, Python 3, the pinned Recomp Achievements SDK checkout, its Release x64 `/MT` static library, the local generated `full.cpp`, and a local x64 decoder DLL:

```powershell
python tools/build_windows.py `
  --kernel-source D:\goal-private\kernel\full.cpp `
  --sdk D:\deps\RecompAchievements `
  --sdk-lib D:\deps\RecompAchievements\build\Release\rl_achievements.lib `
  --capsimg D:\goal-private\decoder\capsimg.dll `
  --edition-patch D:\goal-private\modern\edition.patch `
  --out D:\goal-private\build\windows
```

The script compiles the public Windows frontend and host models, links the local generated translation and pinned SDK, copies the decoder beside the executable, and places `edition.patch` in `modern\edition.patch` so first-run IPF import can build the local European edition. The build report records input hashes. Keep the patch and imported user data local; do not commit them.

## Android ARM64 build

Supply Android command-line tools (build-tools 35), API 35, NDK r30, JDK 17, the same local generated `full.cpp`, the exact SDK checkout, a local ARM64 CAPSImg library/source archive/license, and the private `modern` folder created above. Build the ARM64 decoder from the exact CAPSImg pin with `tools/build_capsimg_android.py`:

```powershell
python tools/build_capsimg_android.py `
  --source D:\deps\capsimg `
  --ndk D:\Android\ndk\30.0.1492268 `
  --out D:\goal-private\decoder
```

The decoder script checks the exact source commit and emits a source archive, licence copy and hash report. Then build Android:

```powershell
python integration/android/build.py `
  --jdk D:\Android\jdk-17 `
  --build-tools D:\Android\build-tools\35.0.0 `
  --platform D:\Android\platforms\android-35 `
  --ndk D:\Android\ndk\30.0.1492268 `
  --kernel-source D:\goal-private\kernel\full.cpp `
  --modern-data-dir D:\goal-private\modern `
  --capsimg D:\goal-private\decoder\libcapsimage.so `
  --capsimg-source-archive D:\goal-private\decoder\capsimg-source.zip `
  --capsimg-license D:\goal-private\decoder\LICENCE.txt `
  --achievements-sdk D:\deps\RecompAchievements `
  --work-dir D:\goal-private\build\android `
  --output D:\goal-private\build\GOAL-v1.0.9-android-arm64.apk
```

Set `GOAL_KEYSTORE`, `GOAL_KEYSTORE_ALIAS`, `GOAL_KEYSTORE_PASSWORD` and `GOAL_KEY_PASSWORD` in the local build environment. The signing key and credentials are not stored in the repository. This script makes an APK without original game files; first launch imports the user's own copies. It checks the APK archive, 16 KiB alignment, signature and game-data absence, then records SHA-256 in `build-report-arm64-v8a.json`.

## Verification boundary

The repository contains host-level observer tests and the release manifests. A clean-room, end-to-end rebuild is only confirmed after a maintainer runs both commands with private local inputs and compares the output behavior and checksums. The public Windows DLL is attributed to the FS-UAE package by exact hash, but not to a specific upstream source commit or build recipe. No claim is made here that the public repo alone can regenerate the private game translation without the builder's own code-path captures.
