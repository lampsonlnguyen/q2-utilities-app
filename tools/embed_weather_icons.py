#!/usr/bin/env python3
"""Embed the original 64px JPEGs so Weather can publish art from RAM."""
import pathlib
import sys
from PIL import Image

source, output = map(pathlib.Path, sys.argv[1:])
names = "cloudy drizzle fog overcast partly rain showers snow snowshowers sunny thunder".split()
lines = ["/* Generated from original weather icons. */"]
for name in names:
    path = source / (name + ".jpg")
    with Image.open(path) as im:
        assert im.format == "JPEG" and im.size == (64, 64)
        im.verify()
    data = path.read_bytes()
    lines.append("static const unsigned char jpeg_" + name + "[] = {")
    for offset in range(0, len(data), 16):
        lines.append("    " + ",".join(f"0x{x:02x}" for x in data[offset:offset+16]) + ",")
    lines.append("};")
lines.append("static const struct embedded_icon { const char *name; const unsigned char *bytes; size_t size; } embedded_icons[] = {")
for name in names:
    lines.append(f'    {{"{name}", jpeg_{name}, sizeof jpeg_{name}}},')
lines.append("};")
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text("\n".join(lines) + "\n")
