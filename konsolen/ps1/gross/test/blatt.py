#!/usr/bin/env python3
"""Bilderbogen aus PNG (8 Bit RGB/RGBA) ohne Zusatzpakete.   blatt.py AUS.png SPALTEN bild.png ..."""
import struct, sys, zlib
def lies(p):
    d = open(p, "rb").read(); i = 8; z = b""
    while i < len(d):
        n, t = struct.unpack(">I4s", d[i:i + 8]); k = d[i + 8:i + 8 + n]; i += 12 + n
        if t == b"IHDR": w, h, bit, art = struct.unpack(">IIBB", k[:10])
        elif t == b"IDAT": z += k
    b = {2: 3, 6: 4}[art]; assert bit == 8; r = zlib.decompress(z); s = w * b; alt = bytearray(s); aus = []
    for y in range(h):
        f = r[y * (s + 1)]; l = bytearray(r[y * (s + 1) + 1:(y + 1) * (s + 1)])
        for x in range(s if f else 0):
            a = l[x - b] if x >= b else 0; o = alt[x]; c = alt[x - b] if x >= b else 0
            if f == 1: v = a
            elif f == 2: v = o
            elif f == 3: v = (a + o) >> 1
            else: q = a + o - c; pa, pb, pc = abs(q - a), abs(q - o), abs(q - c); v = a if pa <= pb and pa <= pc else o if pb <= pc else c
            l[x] = (l[x] + v) & 255
        alt = l; aus.append(bytes(l) if b == 3 else bytes(v for i in range(0, s, 4) for v in l[i:i + 3]))
    return w, h, aus
if __name__ == "__main__":
    sp = int(sys.argv[2]); B = [lies(p) for p in sys.argv[3:]]; w, h = B[0][0], B[0][1]; z = []
    for i in range(0, len(B), sp):
        R = B[i:i + sp]
        for y in range(h): z.append(b"\0" + b"".join(r[2][y] + b"\0" * 12 for r in R) + b"\0" * (3 * (w + 4) * (sp - len(R))))
        z += [b"\0" * (1 + 3 * (w + 4) * sp)] * 4
    k = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    open(sys.argv[1], "wb").write(b"\x89PNG\r\n\x1a\n" + k(b"IHDR", struct.pack(">IIBBBBB", (w + 4) * sp, len(z), 8, 2, 0, 0, 0)) + k(b"IDAT", zlib.compress(b"".join(z), 9)) + k(b"IEND", b""))
