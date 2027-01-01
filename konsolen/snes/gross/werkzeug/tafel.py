#!/usr/bin/env python3
"""Mehrere Bildschirmfotos auf eine Tafel. tafel.py ZIEL.png SPALTEN BILD.png ... (nur Standardbibliothek)"""
import struct, sys, zlib
def lies(p):
    d = open(p, 'rb').read(); o = 8; z = b''; pal = b''
    while o < len(d):
        n = struct.unpack('>I', d[o:o + 4])[0]; t = d[o + 4:o + 8]; v = d[o + 8:o + 8 + n]; o += 12 + n
        if t == b'IHDR': b, h, tief, art = struct.unpack('>IIBB', v[:10])
        elif t == b'IDAT': z += v
        elif t == b'PLTE': pal = v
    k = {2: 3, 6: 4, 3: 1}[art]; r = zlib.decompress(z); s = b * k; alt = bytearray(s); aus = []
    for y in range(h):
        f = r[y * (s + 1)]; l = bytearray(r[y * (s + 1) + 1:(y + 1) * (s + 1)])
        for i in range(s):
            a = l[i - k] if i >= k else 0; u = alt[i]; c = alt[i - k] if i >= k else 0
            if f == 1: l[i] = l[i] + a & 255
            elif f == 2: l[i] = l[i] + u & 255
            elif f == 3: l[i] = l[i] + (a + u) // 2 & 255
            elif f == 4: q = a + u - c; w = min((abs(q - a), 0, a), (abs(q - u), 1, u), (abs(q - c), 2, c))[2]; l[i] = l[i] + w & 255
        alt = l
        aus.append(b''.join(pal[v * 3:v * 3 + 3] for v in l) if k == 1 else bytes(l) if k == 3 else b''.join(bytes(l[i:i + 3]) for i in range(0, s, 4)))
    return b, h, aus
ziel, sp, *n = sys.argv[1:]; sp = int(sp); B = [lies(p) for p in n]; b, h = B[0][:2]; zeilen = []
for r in range(0, len(B), sp):
    q = B[r:r + sp]
    for y in range(h): zeilen.append(b'\0' + b'\xff\xff\xff'.join(t[2][y] for t in q).ljust(sp * (b * 3 + 3) - 3, b'\0'))
    zeilen.append(b'\0' + b'\xff' * (sp * (b * 3 + 3) - 3))
st = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
open(ziel, 'wb').write(b'\x89PNG\r\n\x1a\n' + st(b'IHDR', struct.pack('>IIBBBBB', sp * (b + 1) - 1, len(zeilen), 8, 2, 0, 0, 0)) + st(b'IDAT', zlib.compress(b''.join(zeilen), 9)) + st(b'IEND', b''))
