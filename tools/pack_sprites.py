#!/usr/bin/env python3
"""Packs sprite sheets into the .acsp file the app embeds.

usage: pack_sprites.py <dir with walk.png sit.png sleep.png swat.png> <out.acsp> [cell=640] [size=256]

Layout, little endian: "ACSP", u16 version=1, u16 frame size, u16 clip count, then per clip u16 frame
count, then per frame u32 byte length, then the WebP frames in the same order.
"""
import io, struct, sys
from PIL import Image

CLIPS = ["walk", "sit", "sleep", "swat"]

def main():
    src, out = sys.argv[1], sys.argv[2]
    cell = int(sys.argv[3]) if len(sys.argv) > 3 else 640
    size = int(sys.argv[4]) if len(sys.argv) > 4 else 256
    counts, blobs = [], []
    for name in CLIPS:
        sheet = Image.open(f"{src}/{name}.png").convert("RGBA")
        n = sheet.width // cell
        counts.append(n)
        for i in range(n):
            f = sheet.crop((i * cell, 0, (i + 1) * cell, cell))
            # Resize premultiplied so transparent pixels don't bleed a fringe into the edge.
            f = f.convert("RGBa").resize((size, size), Image.LANCZOS).convert("RGBA")
            b = io.BytesIO()
            f.save(b, "WEBP", quality=92, method=6, exact=False)
            blobs.append(b.getvalue())
    with open(out, "wb") as o:
        o.write(b"ACSP" + struct.pack("<HHH", 1, size, len(CLIPS)))
        for n in counts:
            o.write(struct.pack("<H", n))
        for b in blobs:
            o.write(struct.pack("<I", len(b)))
        for b in blobs:
            o.write(b)
    print(out, counts, sum(len(b) for b in blobs))

main()
