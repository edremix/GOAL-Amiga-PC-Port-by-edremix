# Windows frontend integration

This repository distributes binaries and documentation, not the generated original-game kernel. The support implementation and frontend patch are provided here for review and reuse in the existing development workspace.

Copy launcher_support.hpp beside video_main.cpp in the development startup directory, apply frontend.patch from the Goal-Recomp directory, and relink the existing frontend with comdlg32.lib added to its existing link libraries. The header reuses the established ipf_import.hpp, sha256.hpp and import_expected.hpp validation/import routines. No interpreter, ROM, generated game data or keys are added to this repository.

The normal existing flags and storage paths stay unchanged without --data or RECOMPLAUNCHER_DATA. Launcher-managed starts use --data={data}, --quick-start and, for preparation, --prepare --disc1=PATH --disc2=PATH. The single shipped game executable handles both preparation and play. Its GUI entry point preserves inherited stdout/stderr pipes without opening a console. Without imported data, an ordinary standalone portable start offers two IPF pickers. No self-update or network downloader exists in either frontend or the preparation step.

The managed data path contains imported game-data/, prepared-v1.txt, Anzeige.ini, the ten save slots and their backups, an optional Datenpaket.csv, logs/ and Fehlerbericht/. It wins over the executable directory. Setup writes only there, removes fixed interrupted-import staging directories safely, verifies all seven output hashes and commits via a staged directory. Repeated/current setup prints progress 1 Already built. Retained original data can regenerate the European edition without the IPFs. A wrong named disc prints wrong-input disc1/disc2 and returns 2; other import errors return 3.

Native Linux/macOS builds are not shipped. The Windows path through Proton and Steam Deck has not been tested; no AppImage layout is claimed. Android remains the existing signed standalone APK with its own first-launch document pickers and private saves. Its version becomes 1.0.6 / code 106; its package name and project-specific update signing certificate stay unchanged.
