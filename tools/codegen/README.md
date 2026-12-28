# Local static kernel generation

The generator is generic code. It reads a `master.dex` file, a locally collected PC list and optional local instruction-byte snapshots, then writes a private C++ translation. No generated game C++ or PC map is checked in.

Install the exact Python dependencies from `requirements.txt` in a local virtual environment. The local discovery helper uses Unicorn 2.1.4 with an explicit M68000 model and stops at unmodeled I/O. It can write RAM snapshots for local continuation; keep those files outside this repository.

Use the importer's verified local `master.dex`, both locally imported disk payloads and the local sector-validity report. The following diagnostic run produces candidate PCs and instruction snapshots in a private folder; review it and repeat with more scenarios as needed. Its startup trace is not complete-game coverage:

```powershell
python tools/codegen/missing_sector_report.py `
  D:\goal-private\original\disk2\disk2.valid `
  D:\goal-private\kernel\disk2-missing.json

python tools/codegen/discover_startup.py `
  D:\goal-private\original\disk1\master.dex `
  D:\goal-private\original\sector-images\disk1.adf `
  D:\goal-private\original\sector-images\disk2.partial.bin `
  D:\goal-private\kernel\disk2-missing.json `
  D:\goal-private\kernel\full-pcs.json
```

The importer should write only into private folders. These are locally produced sector payloads, not distributable inputs. For video/input scenarios, add `--video`, optionally `--input-script FILE` and `--stop-at-frame N`; use `--capture` only for local diagnostics. The input script is plain text, one row per frame: `frame joy0 joy1 ciaa-pins`.

Generate the translated C++ from the reviewed local PC list and optional collected instruction bytes:

```powershell
python tools/generate_local_kernel.py `
  --program D:\goal-private\original\disk1\master.dex `
  --pc-map D:\goal-private\kernel\full-pcs.json `
  --snapshots D:\goal-private\kernel\full-pcs.bytes.json `
  --output D:\goal-private\kernel\full.cpp
```

The generator refuses missing files and records SHA-256 hashes of its local inputs and output. Rebuilds are reproducible for identical input files, dependency versions and compiler flags. A PC map is an explicit input: the repository does not ship one and this helper does not claim that a single startup trace covers every game state. Capture and validate every code path needed for the build you intend to reproduce.
