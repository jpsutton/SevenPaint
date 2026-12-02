#!/usr/bin/env python3
"""Print a stable hash manifest of rendered PNGs.

Usage: hash_goldens.py [directory]

The default directory is tests/golden/qt. In CI the directory is the output of
the app self-test hook, so the manifest compares real render output across
platforms. The hash covers the decoded pixels, not the file: each platform's
Qt may compress PNGs differently. Images with text are left out, since each
platform's fonts render it differently.
"""
from hashlib import sha256
from pathlib import Path
import struct
import sys
import zlib


def png_pixels(data: bytes) -> bytes:
    """Width, height and 8-bit RGBA pixels of a non-interlaced 8-bit PNG."""
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("not a PNG")
    pos = 8
    idat = b""
    width = height = depth = colour = interlace = None
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, colour, _, _, interlace = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break
    channels = {0: 1, 2: 3, 4: 2, 6: 4}.get(colour)
    if depth != 8 or interlace != 0 or channels is None:
        raise ValueError(f"unsupported PNG (depth {depth}, colour type {colour}, interlace {interlace})")

    raw = zlib.decompress(idat)
    stride = width * channels
    out = bytearray()
    previous = bytearray(stride)
    for y in range(height):
        start = y * (stride + 1)
        kind = raw[start]
        row = bytearray(raw[start + 1:start + 1 + stride])
        for i in range(stride):
            left = row[i - channels] if i >= channels else 0
            up = previous[i]
            if kind == 1:
                row[i] = (row[i] + left) & 0xFF
            elif kind == 2:
                row[i] = (row[i] + up) & 0xFF
            elif kind == 3:
                row[i] = (row[i] + ((left + up) >> 1)) & 0xFF
            elif kind == 4:
                upleft = previous[i - channels] if i >= channels else 0
                p = left + up - upleft
                pa, pb, pc = abs(p - left), abs(p - up), abs(p - upleft)
                pred = left if pa <= pb and pa <= pc else (up if pb <= pc else upleft)
                row[i] = (row[i] + pred) & 0xFF
        previous = row
        for x in range(width):
            px = row[x * channels:(x + 1) * channels]
            if channels == 1:
                out += bytes((px[0], px[0], px[0], 255))
            elif channels == 2:
                out += bytes((px[0], px[0], px[0], px[1]))
            elif channels == 3:
                out += px + b"\xff"
            else:
                out += px
    return struct.pack(">II", width, height) + bytes(out)


# "\n" line ends on every platform, so the manifests compare byte for byte.
sys.stdout.reconfigure(newline="\n")
root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent / "golden" / "qt"
for path in sorted(root.rglob("*.png")):
    name = path.name
    if "text" in name:
        continue
    digest = sha256(png_pixels(path.read_bytes())).hexdigest()
    print(f"{digest}  {path.relative_to(root).as_posix()}")
