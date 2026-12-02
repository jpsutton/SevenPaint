#!/usr/bin/env python3
"""Regenerate the committed application icons from the SVG source.

Usage: generate_icons.py SVG OUT_DIR MAGICK

Writes sevenpaint.ico (Windows) and sevenpaint.icns (macOS) next to each other.
This is driven by the optional `sevenpaint-icons` CMake target and is only run
when ImageMagick is available. Normal builds use the committed files.
"""

import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ICO_SIZES = "256,128,64,48,32,24,16"

# (file name inside the .iconset, ICNS element type, pixel size)
ICNS_ENTRIES = (
    ("icon_16x16.png", b"icp4", 16),
    ("icon_16x16@2x.png", b"ic11", 32),
    ("icon_32x32.png", b"icp5", 32),
    ("icon_32x32@2x.png", b"ic12", 64),
    ("icon_128x128.png", b"ic07", 128),
    ("icon_128x128@2x.png", b"ic13", 256),
    ("icon_256x256.png", b"ic08", 256),
    ("icon_256x256@2x.png", b"ic14", 512),
    ("icon_512x512.png", b"ic09", 512),
    ("icon_512x512@2x.png", b"ic10", 1024),
)


def render(magick: str, svg: Path, size: int, out: Path) -> None:
    subprocess.run(
        [magick, str(svg), "-background", "none", "-strip", "-resize", f"{size}x{size}", str(out)],
        check=True,
    )


def make_ico(magick: str, svg: Path, out: Path) -> None:
    subprocess.run(
        [
            magick,
            str(svg),
            "-background",
            "none",
            "-strip",
            "-define",
            f"icon:auto-resize={ICO_SIZES}",
            str(out),
        ],
        check=True,
    )


def make_icns(magick: str, svg: Path, out: Path) -> None:
    chunks = []
    with tempfile.TemporaryDirectory() as tmp:
        iconset = Path(tmp)
        for name, element, size in ICNS_ENTRIES:
            png = iconset / name
            render(magick, svg, size, png)
            data = png.read_bytes()
            chunks.append(element + struct.pack(">I", len(data) + 8) + data)
    body = b"".join(chunks)
    out.write_bytes(b"icns" + struct.pack(">I", len(body) + 8) + body)


def main() -> int:
    if len(sys.argv) != 4:
        print(__doc__, file=sys.stderr)
        return 2
    svg = Path(sys.argv[1]).resolve()
    out_dir = Path(sys.argv[2]).resolve()
    magick = sys.argv[3]
    out_dir.mkdir(parents=True, exist_ok=True)
    make_ico(magick, svg, out_dir / "sevenpaint.ico")
    make_icns(magick, svg, out_dir / "sevenpaint.icns")
    print(f"wrote {out_dir / 'sevenpaint.ico'} and {out_dir / 'sevenpaint.icns'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
