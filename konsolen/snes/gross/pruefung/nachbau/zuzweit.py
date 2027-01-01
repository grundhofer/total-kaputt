#!/usr/bin/env python3
"""Zu zweit im Nachbau: beide Seiten spielen zufaellig. zuzweit.py [N] [LEVEL ...]   Faellt ein Haus auf die erste Handlung? Wie lang ist eine Runde, wer gewinnt?"""
import sys
from nb import *
if __name__ == '__main__':
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 200; l = level.level(); nur = [int(a) for a in sys.argv[2:]] or [1, 2, 4, 6, 10]
    for i, v in enumerate(l):
        if v['nr'] not in nur: continue
        da = lambda x, y, z: 0 <= x < 10 and 0 <= z < 10 and 0 <= y < 8 and v['b'][x + 10 * (z + 10 * y)]
        erst = [a << 12 | idx(x + 1, 10 - z, y) for a in range(2 if v['nr'] in (1, 4) else 3) for y in range(8) for z in range(10) for x in range(10) if da(x, y, z) and y <= (3, 7, 3)[a]]      # Grenzen wie in zuzweit.c, zz_darf(); was dort verboten ist, wertet zu_zweit() nicht
        e = laufe(l, [f'{i + 1} = 100 0 1 z {c} 0 400' for c in erst]); s = [c for c, x in zip(erst, e) if x['sieger'] == 0 and x['zuege'] == 1]
        a = laufe(l, [f'{i + 1} = 100 0 {k} z -1 {k & 1} 60000' for k in range(1, n + 1)]); z = sorted(x['zuege'] for x in a)
        print(f"Haus {v['nr']}: {len(s)} von {len(erst)} ersten Handlungen gewinnen sofort (Hammer, Kanone, Ladung: {[sum(c >> 12 == a for c in s) for a in range(3)]}); Zuege {z[0]} bis {z[-1]}, Mitte {z[n // 2]}; wer beginnt, gewinnt {sum(x['sieger'] == (k & 1) for k, x in enumerate(a, 1)) * 100 // n} %, niemand {sum(x['sieger'] > 1 for x in a) * 100 // n} %")
