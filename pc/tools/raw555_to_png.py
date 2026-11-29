#!/usr/bin/env python3
"""Development: convert a raw 15-bit PS1 image (little-endian RGB555) to PNG.
Usage: raw555_to_png.py <in.raw> <width> <out.png>"""
import struct, sys, zlib
d = open(sys.argv[1], 'rb').read(); w = int(sys.argv[2]); h = len(d) // (2 * w)
rows = bytearray()
for y in range(h):
    rows.append(0)
    for x in range(w):
        v = d[(y * w + x) * 2] | d[(y * w + x) * 2 + 1] << 8
        rows += bytes(((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3))
def chunk(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
open(sys.argv[3], 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
                             chunk(b'IDAT', zlib.compress(bytes(rows))) + chunk(b'IEND', b''))
