"""Generate private translated C++ from files created by the user's own copy.

No original bytes, PC maps, traces, RAM images, or generated game code are
stored in this repository. Inputs and output must stay in the local workspace.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "codegen"))
from lift_startup import generate


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--program", type=Path, required=True,
                        help="locally imported master.dex")
    parser.add_argument("--pc-map", type=Path, required=True,
                        help="locally discovered JSON list of guest PCs")
    parser.add_argument("--snapshots", type=Path,
                        help="local JSON map of PC to one or more instruction byte strings")
    parser.add_argument("--output", type=Path, required=True,
                        help="private generated C++ path (for example local/full.cpp)")
    args = parser.parse_args()
    for path in (args.program, args.pc_map):
        if not path.is_file():
            parser.error(f"missing local input: {path}")
    if args.snapshots and not args.snapshots.is_file():
        parser.error(f"missing local snapshot map: {args.snapshots}")
    pcs = json.loads(args.pc_map.read_text(encoding="utf-8"))
    if not isinstance(pcs, list) or not pcs or any(not isinstance(pc, int) for pc in pcs):
        parser.error("--pc-map must be a non-empty JSON list of integer guest PCs")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    generate(args.program, args.pc_map, args.output, args.snapshots)
    print(json.dumps({
        "generated_source": str(args.output.resolve()),
        "generated_source_sha256": sha(args.output),
        "program_sha256": sha(args.program),
        "pc_map_sha256": sha(args.pc_map),
        "snapshots_sha256": sha(args.snapshots) if args.snapshots else None,
        "guest_pc_count": len(set(pcs)),
        "private_local_inputs": True,
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
