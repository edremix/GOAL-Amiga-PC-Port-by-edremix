"""Build the pinned CAPSImg source for Android ARM64, without game assets."""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import subprocess
from pathlib import Path

PIN = "ed4cb0912fb1a2a0d5203111c6f6abd50d411b56"
TREE_PIN = "c781c126df7dfff9ee2430ecef3ff4d984e1b116"
ROOT = Path(__file__).resolve().parents[1]


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def verify_unpacked_source(source: Path, manifest_path: Path) -> None:
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if manifest.get("sha") != PIN or manifest.get("truncated"):
        raise ValueError("CAPSImg source manifest is not the complete pinned commit tree")
    entries = {entry["path"]: entry for entry in manifest["tree"]}
    expected_files = {path for path, entry in entries.items() if entry["type"] == "blob"}
    actual_files = {
        path.relative_to(source).as_posix()
        for path in source.rglob("*")
        if path.is_file() and ".git" not in path.relative_to(source).parts
    }
    if actual_files != expected_files:
        raise ValueError("Unpacked CAPSImg file list differs from the verified commit tree")

    def tree_hash(prefix: str = "") -> bytes:
        names = set()
        for path in entries:
            if prefix:
                if not path.startswith(prefix + "/"):
                    continue
                rest = path[len(prefix) + 1:]
            else:
                rest = path
            names.add(rest.split("/", 1)[0])
        children = []
        for name in names:
            path = f"{prefix}/{name}" if prefix else name
            entry = entries[path]
            if entry["type"] == "tree":
                digest = tree_hash(path)
                if digest.hex() != entry["sha"]:
                    raise ValueError(f"CAPSImg tree hash mismatch: {path}")
            else:
                content = (source / Path(path)).read_bytes()
                digest = hashlib.sha1(b"blob " + str(len(content)).encode() + b"\0" + content).digest()
                if digest.hex() != entry["sha"]:
                    raise ValueError(f"CAPSImg source hash mismatch: {path}")
            mode = format(int(entry["mode"], 8), "o").encode()
            suffix = "/" if entry["type"] == "tree" else ""
            sort_name = (name + suffix).encode()
            children.append((sort_name, mode + b" " + name.encode() + b"\0" + digest))
        body = b"".join(item for _, item in sorted(children, key=lambda pair: pair[0]))
        return hashlib.sha1(b"tree " + str(len(body)).encode() + b"\0" + body).digest()

    if tree_hash().hex() != TREE_PIN:
        raise ValueError("Unpacked CAPSImg source does not match the pinned Git tree")


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source", type=Path, required=True, help="git checkout at the CAPSImg pin")
    p.add_argument("--source-manifest", type=Path, default=ROOT / "third_party/capsimg-tree.json",
                   help="verified Git tree manifest for an unpacked source archive")
    p.add_argument("--ndk", type=Path, required=True)
    p.add_argument("--out", type=Path, required=True, help="private output directory")
    a = p.parse_args()
    git_dir = a.source / ".git"
    if git_dir.exists():
        rev = subprocess.run(["git", "-C", str(a.source), "rev-parse", "HEAD"],
                             check=True, capture_output=True, text=True).stdout.strip()
        if rev != PIN:
            p.error(f"CAPSImg checkout must be {PIN}, found {rev}")
    else:
        try:
            verify_unpacked_source(a.source, a.source_manifest)
        except (OSError, ValueError, KeyError) as error:
            p.error(str(error))
        rev = PIN
    toolchain = a.ndk / "toolchains/llvm/prebuilt/windows-x86_64"
    compiler = toolchain / "bin/clang++.exe"
    if not compiler.is_file():
        p.error("NDK r30 Windows clang++ was not found")
    a.out.mkdir(parents=True, exist_ok=True)
    (a.out / "config.h").write_text("#define HAVE_FSEEKO 1\n#define HAVE_FTELLO 1\n", encoding="ascii")
    parts = ["CAPSImg", "Codec", "Core", "Device", "LibIPF"]
    include = [f"-I{a.out}"] + [f"-I{a.source / part}" for part in parts]
    common = [str(compiler), "--target=aarch64-linux-android24",
              "--sysroot=" + str(toolchain / "sysroot"), "-std=c++11", "-O2", "-fPIC",
              "-fexceptions", "-Wno-deprecated", "-Wno-c++11-narrowing", *include]
    sources = [file for part in ["CAPSImg", "Codec", "Core"]
               for file in sorted((a.source / part).glob("*.cpp"))
               if file.name not in {"dllmain.cpp", "CAPSImg.cpp"}]
    objects = []
    for source in sources:
        obj = a.out / (source.stem + ".o")
        subprocess.run(common + ["-c", str(source), "-o", str(obj)], check=True)
        objects.append(str(obj))
    library = a.out / "libcapsimage.so"
    subprocess.run(common + ["-shared", "-static-libstdc++", *objects,
                    "-Wl,--no-undefined", "-Wl,-z,max-page-size=16384",
                    "-Wl,-z,common-page-size=16384", "-o", str(library)], check=True)
    archive = a.out / "capsimg-source.zip"
    with __import__("zipfile").ZipFile(archive, "w", __import__("zipfile").ZIP_DEFLATED) as z:
        for source in a.source.rglob("*"):
            if source.is_file() and ".git" not in source.relative_to(a.source).parts:
                z.write(source, source.relative_to(a.source))
    shutil.copy2(a.source / "LICENCE.txt", a.out / "LICENCE.txt")
    report = {"source_commit": rev, "library": library.name, "sha256": sha(library),
              "source_archive_sha256": sha(archive), "abi": "arm64-v8a",
              "android_api": 24, "page_alignment": 16384}
    (a.out / "build-report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
