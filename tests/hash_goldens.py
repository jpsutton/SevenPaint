#!/usr/bin/env python3
"""Print a stable hash manifest of the Qt golden images.

Text rendering differs between OS font engines, so text goldens are excluded
from the cross-OS exact-match check (see QT6-PLAN.md section 6, I1).
"""
from hashlib import sha256
from pathlib import Path

root = Path(__file__).resolve().parent / "golden" / "qt"
for path in sorted(root.rglob("*.png")):
    if "text" in path.name:
        continue
    digest = sha256(path.read_bytes()).hexdigest()
    print(f"{digest}  {path.relative_to(root).as_posix()}")
