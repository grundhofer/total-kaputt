#!/usr/bin/env python3
"""Dasselbe ROM in einem zweiten Emulator (bsnes) laufen lassen, ohne Fenster und Ton.

zweitmeinung.py NAME BILDER [von-bis:taste ...] [-- VARIABLE ...]
Zeigt 16-Bit-Variablen, Stoppuhr-Werte (falls im ROM) und die Lautstaerke je
halbe Sekunde. Legt bild.png und ton.wav in build/NAME/bsnes/ ab.
"""
import os, re, struct, subprocess, sys, wave, zlib

hier = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
kern = os.path.join(hier, '../../../ketten/snes/bsnes')
name, bilder, rest = sys.argv[1], sys.argv[2], sys.argv[3:]
i = rest.index('--') if '--' in rest else len(rest)
tasten, variablen = rest[:i], rest[i + 1:]
z = os.path.join(hier, 'build', name, 'bsnes')
os.makedirs(z, exist_ok=True)
a = [os.path.join(z, n) for n in ('wram.bin', 'bild.ppm', 'ton.raw')]
rate = int(subprocess.run([kern + '/zweitmeinung', kern + '/bsnes_libretro.dylib',
                           os.path.join(hier, 'build', name, name + '.sfc'), bilder, *a, *tasten],
                          check=True, stdout=subprocess.PIPE, text=True).stdout.split()[-1])
w = open(a[0], 'rb').read()
sym = {m[1]: int(m[2], 16) for m in re.finditer(
    r'\["(\w+)"\]=\{(0x\w+)', open(os.path.join(hier, 'build', name, name + '_symbole.lua')).read())}


def u16(n, i=0):
    adr = sym[n] & 0x1ffff if sym[n] >= 0x7e0000 else sym[n]
    return struct.unpack_from('<H', w, adr + 2 * i)[0]


for v in variablen:
    print(f'{v} = {u16(v)}')
if 'erg_v' in sym:
    lage = lambda n: (u16('erg_v', n) - 225) % 262 * 1364 + u16('erg_h', n) * 4
    t = [((u16('erg_b', 2 * i + 1) - u16('erg_b', 2 * i)) & 255) * 357368 + lage(2 * i + 1) - lage(2 * i)
         for i in range(16) if u16('erg_v', 2 * i)]
    print('Stoppuhr:', *[x - t[0] for x in t[1:]])

kopf, masse, _, px = open(a[1], 'rb').read().split(b'\n', 3)
b, h = map(int, masse.split())
f = b // 256                                 # bsnes liefert 512x448, zurueck auf 256x224
zeilen = b''.join(b'\0' + b''.join(px[(y * b + x) * 3:(y * b + x) * 3 + 3] for x in range(0, b, f))
                  for y in range(0, h, f))
st = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
open(os.path.join(z, 'bild.png'), 'wb').write(
    b'\x89PNG\r\n\x1a\n' + st(b'IHDR', struct.pack('>IIBBBBB', b // f, h // f, 8, 2, 0, 0, 0)) +
    st(b'IDAT', zlib.compress(zeilen)) + st(b'IEND', b''))
roh = open(a[2], 'rb').read()
with wave.open(os.path.join(z, 'ton.wav'), 'wb') as o:
    o.setnchannels(2); o.setsampwidth(2); o.setframerate(rate); o.writeframes(roh)
s = struct.unpack(f'<{len(roh) // 2}h', roh)
print('Ton, Spitze je halbe Sekunde:', *[max(map(abs, s[k:k + rate])) for k in range(0, len(s), rate)])
for p in a[1:]:
    os.remove(p)
