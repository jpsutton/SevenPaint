#!/usr/bin/env python3
"""Print a stable hash manifest of rendered PNGs.

Usage: hash_goldens.py [directory]

The default directory is tests/golden/qt. In CI the directory is the output of
the app self-test hook, so the manifest compares real render output across OSes.
Text and the antialiased text/arc pattern are excluded: font rasterisers differ
per OS (see QT6-PLAN.md section 6, I1).
"""
from hashlib import sha256
from pathlib import Path
import sys

root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent / "golden" / "qt"
for path in sorted(root.rglob("*.png")):
    name = path.name
    if "text" in name or "pattern" in name:
        continue
    digest = sha256(path.read_bytes()).hexdigest()
    print(f"{digest}  {path.relative_to(root).as_posix()}")
