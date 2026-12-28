"""Write the local missing-sector list expected by discover_startup.py."""
import argparse
import json
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("disk2_valid", type=Path)
p.add_argument("output", type=Path)
a = p.parse_args()
valid = a.disk2_valid.read_bytes()
if len(valid) != 1760 or any(value not in (0, 1) for value in valid):
    p.error("disk2.valid must be the 1760-byte local IPF import validity map")
a.output.parent.mkdir(parents=True, exist_ok=True)
a.output.write_text(json.dumps({"missing_sectors": [i for i, value in enumerate(valid) if not value]}, indent=2) + "\n", encoding="utf-8")
