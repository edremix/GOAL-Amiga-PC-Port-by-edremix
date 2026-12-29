"""Build the Windows 1.0.10 frontend around a locally generated game kernel."""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import subprocess
from pathlib import Path

SDK_COMMIT = "e4646fba61fe46442ccbc87c1690a74dd9b73de5"
ROOT = Path(__file__).resolve().parents[1]


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--kernel-source", type=Path, required=True,
                   help="private locally generated full.cpp; never commit this file")
    p.add_argument("--sdk", type=Path, required=True,
                   help="RecompAchievements checkout at the pinned commit")
    p.add_argument("--sdk-lib", type=Path, required=True,
                   help="Release x64 static-runtime rl_achievements.lib")
    p.add_argument("--capsimg", type=Path, required=True,
                   help="local x64 CAPSImg DLL; package origin is recorded separately")
    p.add_argument("--edition-patch", type=Path, required=True,
                   help="private locally generated modern/edition.patch; never commit this file")
    p.add_argument("--out", type=Path, required=True)
    a = p.parse_args()
    if (not a.kernel_source.is_file() or not a.sdk_lib.is_file() or
            not a.capsimg.is_file() or not a.edition_patch.is_file()):
        p.error("kernel source, SDK library, decoder and edition patch must all be local files")
    rev = subprocess.run(["git", "-C", str(a.sdk), "rev-parse", "HEAD"],
                         check=True, capture_output=True, text=True).stdout.strip()
    if rev != SDK_COMMIT:
        p.error(f"SDK commit must be {SDK_COMMIT}, found {rev}")
    a.out.mkdir(parents=True, exist_ok=True)
    objects = a.out / "obj"
    objects.mkdir(exist_ok=True)
    exe = a.out / "Goal-Original-Spiel.exe"
    shared = ROOT / "integration" / "shared"
    win = ROOT / "integration" / "windows"
    android_native = ROOT / "integration" / "android" / "native"
    command = ["cl", "/nologo", "/utf-8", "/std:c++17", "/O2", "/EHsc", "/MT",
               f"/I{shared}", f"/I{win}", f"/I{android_native}", f"/I{a.sdk / 'sdk' / 'include'}",
               str(a.kernel_source.resolve()), str(shared / "video.cpp"), str(shared / "audio.cpp"),
               str(win / "video_main.cpp"), str(win / "video_window.cpp"),
               f"/Fo{objects}\\", f"/Fe:{exe}", "/link", "/SUBSYSTEM:WINDOWS",
               "/ENTRY:wWinMainCRTStartup", str(a.sdk_lib.resolve()), "user32.lib", "comdlg32.lib",
               "gdi32.lib", "shell32.lib", "winmm.lib", "dinput8.lib", "dxguid.lib"]
    subprocess.run(command, check=True)
    decoder = a.out / "capsimg.dll"
    shutil.copy2(a.capsimg, decoder)
    modern = a.out / "modern"
    modern.mkdir(exist_ok=True)
    shutil.copy2(a.edition_patch, modern / "edition.patch")
    report = {
        "platform": "windows-x64",
        "version": "1.0.10",
        "frontend_commit": "repository source selected by the caller",
        "kernel_source_sha256": sha(a.kernel_source),
        "decoder_sha256": sha(decoder),
        "decoder_source_commit": "source commit/build recipe unverified; package origin verified against FS-UAE CAPSImg 5.1.3",
        "edition_patch_sha256": sha(modern / "edition.patch"),
        "recomp_achievements_sdk_commit": rev,
        "binary": exe.name,
    }
    (a.out / "build-report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
