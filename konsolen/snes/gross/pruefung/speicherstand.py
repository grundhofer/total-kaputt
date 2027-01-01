#!/usr/bin/env python3
"""Baut Batteriestaende fuer den Speichertest: speicherstand.py FALL ZIEL.srm. Aufbau wie in haupt/ablauf.c (sichern, holen)"""
import struct, sys
HAEUSER, KARTEN, KENNUNG = 14, 2, 0x4702
def summe(w, s):
    for v in w: s = ((s << 1 | s >> 15) & 0xffff) ^ v
    return s
def neu(nr, opt, st, pu, geld, siege): w = [KENNUNG, nr, opt] + st + pu + geld + siege; return [summe(w, 0x6b2d)] + w
def alt(n, opt, st, pu): w = [opt] + st + pu; return [summe(w, 0x5a17)] + w
def stand(k): return [(i + k) % 8 for i in range(HAEUSER)], [100 * (i + 1) + k for i in range(HAEUSER)], [500 + k, 700 + k], [k, k + 1]
a, b = neu(5, 0b10110, *stand(1)), neu(6, 0b11101, *stand(2)); w = [0] * 128; fall = sys.argv[1]
if fall == 'zwei': w[64:64 + len(a)] = a; w[0:len(b)] = b                       # beide gut: der neuere gilt
elif fall == 'strom': w[64:64 + len(a)] = a; w[0:len(b)] = b; w[0] = w[1] = 0; w[20] = 0xffff      # beim Schreiben des neueren ging der Strom weg
elif fall == 'umlauf': w[64:64 + len(a)] = neu(3, 0b10110, *stand(1)); w[0:len(b)] = neu(0xfffe, 0b11101, *stand(2))      # Zaehler uebergelaufen: 3 ist neuer als 65534
elif fall == 'alt12': s, p, *_ = stand(3); q = alt(12, 0b01011, s[:12], p[:12]); w[:len(q)] = q
elif fall == 'alt8': s, p, *_ = stand(4); q = alt(8, 0b01011, s[:8], p[:8]); w[:len(q)] = q
elif fall == 'kaputt': w = [(i * 40503 + 77) & 0xffff for i in range(128)]; w[1] = w[65] = KENNUNG
elif fall != 'leer': sys.exit('unbekannter Fall')
if fall == 'leer': w = [0xffff] * 128
r = bytearray(131072); r[0xff00:0x10000] = struct.pack('<128H', *w); open(sys.argv[2], 'wb').write(r)
