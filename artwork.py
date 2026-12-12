#!/usr/bin/env python3
"""Render an original layered-ridge wallpaper to PNG."""
import math
from pathlib import Path
import struct
import sys
import zlib

width, height = 1440, 900
layers = [
    (0.64, 0.140, ((45, 75, 104), (19, 39, 69))),
    (0.73, 0.115, ((33, 67, 96), (13, 29, 52))),
    (0.82, 0.108, ((25, 49, 76), (8, 20, 36))),
    (0.93, 0.088, ((18, 36, 57), (7, 15, 29))),
]

def mix(a, b, fraction):
    fraction = max(0, min(1, fraction))
    return tuple(round(x + (y - x) * fraction) for x, y in zip(a, b))

ridges = []
for index, (baseline, amplitude, _) in enumerate(layers):
    peak = []
    for x in range(width):
        u = x / width
        slope = math.sin(9 * u + index * 1.8)
        detail = sum(math.sin(k * u + index * 2.1) / (i + 2) ** 1.6
                     for i, k in enumerate((19, 46, 88, 155)))
        peak.append(height * (baseline - amplitude * (slope + detail)))
    ridges.append(peak)

pixels = bytearray()
for y in range(height):
    pixels.append(0)
    sky = mix((13, 25, 48), (107, 148, 174), y / (height * 0.8))
    for x in range(width):
        glow = math.exp(-((x / width - 0.75) ** 2 + (y / height - 0.42) ** 2) * 13)
        color = mix(sky, (128, 183, 188), glow * 0.43)
        for ridge, (_, _, tones) in zip(ridges, layers):
            edge = y - ridge[x]
            if edge > -1:
                color = mix(color, mix(tones[0], tones[1], edge / 200), edge + 1)
        pixels.extend(color)

def chunk(kind, payload):
    return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", zlib.crc32(kind + payload))

image = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
image += chunk(b"IDAT", zlib.compress(pixels, 8)) + chunk(b"IEND", b"")
Path(sys.argv[1]).write_bytes(image)
