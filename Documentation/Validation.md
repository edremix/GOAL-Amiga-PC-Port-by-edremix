# GOAL! Amiga PC-Port by edremix

Release 1.0.5 · Validation

## Verification scope

Release 1.0.5 is based on the existing 0.28/0.27 gameplay implementation. Prior component tests cover data-pack validation, bounded player profiles, independent save slots and backup failure handling, pause-menu navigation, touch bounds, controller deadzones, audio buffering/volume with a mocked output device, and offscreen composition.

The existing 45,000-field soak completed without a program halt and checked PCM block size every field. It is not proof of a full match or all competition paths. Penalty-practice entry and competition round progression were exercised. Extra time and a complete normal-match penalty shootout are not fully covered.

New import tests compare all seven generated files byte-for-byte with the established reference data, exercise reversed disk order, and reject invalid inputs before a destination is created. Native library tests also reached the pitch at frame 3,500 through regular automatic startup without a kickoff snapshot, both with default and custom team data. Loading the previous-save backup reproduced the continued state byte-for-byte. PCM block size was checked every field. Package checks verify the presence or absence of original assets, version metadata, icons, native-library alignment and APK signatures. Final automated results are recorded in Release-Verification.json.

Interactive installer dialogs and the new Android first-launch import need confirmation on real devices. No physical sound output or new hardware certification was performed. Some standalone Windows executable test starts could not be completed in this environment; native library tests are recorded separately rather than being presented as successful application startup tests.


Release 1.0.5 uses a shared version for both platforms, the Windows executable and all installers. The Windows destination folder page remains visible during upgrades. When its destination changes, Setup copies all ten save slots and their previous backups, Anzeige.ini and Datenpaket.csv from the registered previous installation. The original files stay in place. Existing destination files are retained: different source files are stored under Previous-installation-data, with numeric suffixes for further conflicts. Repeating migration skips identical copies. Migrated saves and settings are user files and are not removed by uninstall. Portable installations can specify /PREVIOUSDIR= followed by the previous folder. Points 1 and 2 (installation and Android UI checks) were confirmed OK by the user before this release; complete competition coverage remains ongoing.


Release 1.0.5 checks executed the unchanged original 68000 text lookup routines against the original and corrected German tables. Both human-name fields accepted typed input through the original keyboard interrupt and editor. The migrated halftime menu and its quit confirmation were rendered offscreen and visually checked. Regular startup and deterministic backup/resume were rerun with the updated kernel. Android Java/native compilation, APK signatures, alignment and asset separation passed. The new keyboard dialog and settings layout still need a physical Android device check. The separate audio/render pipeline regression test passed; the user previously confirmed the 1.0.1 stadium sound fix on their device.
