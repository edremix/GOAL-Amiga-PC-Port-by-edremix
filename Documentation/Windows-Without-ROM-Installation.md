# GOAL! Amiga PC-Port by edremix

Release 1.0.5 · Windows Without ROM Installation

## Installation — Windows, Without-ROM

Installer: `GOAL-1.0.5-Windows-Without-ROM-Setup.exe`. In these filenames, “ROM” means the original **game disk data**, not an Amiga Kickstart ROM. No Kickstart ROM or emulator is required.

Requirements: Windows 10 or 11, 64-bit x64. Allow approximately 150 MB free space for installation and temporary extraction; saves need about 17 MB per slot plus its previous backup.

1. Close any running copy of the game.
2. Run the installer. It installs for the current Windows user and normally needs no administrator rights.
3. Choose the installation folder. The default is `%LOCALAPPDATA%\Programs\GOAL-PC-Port`. Use a writable folder.
4. On **Original game disk images**, browse to both original IPF files listed below. Setup verifies the files and decodes the required game data before installing it.
5. Click Install. If validation fails, select the supported, unmodified images and retry. No application files are installed before this check succeeds.
6. Finish Setup and start the game from its Start menu shortcut.

Setup adds Start menu shortcuts, an optional desktop shortcut, and an uninstall entry. Uninstall from Windows Settings > Apps. Save files, backups and settings created while playing are not intentionally deleted by the uninstaller. Back up edited `Datenpaket.csv` before uninstalling.

For an existing portable version, copy your `.goal` and `.goal.bak` files into the new application folder after installation. Do not copy old executable files over Release 1.0.5. Existing CSV changes are retained during an upgrade. Both installer variants install the same application and can replace each other.

## Supported original disk images

Only the exact Goal! v1.1 (1993), SPS 1817 edition used by this port is supported. Both images are required; names may differ because validation uses content hashes. Swapped selection order is accepted. A ZIP archive, a different release, an ADF conversion, or a Kickstart ROM is not an accepted substitute.

- `Goal_Disk1of2.ipf` — SHA-256 `d62f7df4b99c1cdde03d58ec48d5cc4cb26466347334f29f75e9ff3e8746ab77`
- `Goal_Disk2of2.ipf` — SHA-256 `59fa58f762ad0a6c3b1e02d53aa36be66997d655ed9cca2f0735f198cc434ed0`

The installer/app contains the recompiled game program and edition replacement patches, but no bundled original IPF images, decoded original game files or preloaded game-memory snapshots. Original data is generated solely from the selected IPFs. The importer does not invent missing disk sectors; the original edition's established sector-validity map is retained.

Next: read `Windows-Without-ROM-Setup.html`. For verification scope, read `Validation.html`.


Release 1.0.5 uses a shared version for both platforms, the Windows executable and all installers. The Windows destination folder page remains visible during upgrades. When its destination changes, Setup copies all ten save slots and their previous backups, Anzeige.ini and Datenpaket.csv from the registered previous installation. The original files stay in place. Existing destination files are retained: different source files are stored under Previous-installation-data, with numeric suffixes for further conflicts. Repeating migration skips identical copies. Migrated saves and settings are user files and are not removed by uninstall. Portable installations can specify /PREVIOUSDIR= followed by the previous folder. Points 1 and 2 (installation and Android UI checks) were confirmed OK by the user before this release; complete competition coverage remains ongoing.
