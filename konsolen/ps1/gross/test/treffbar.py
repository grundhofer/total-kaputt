#!/usr/bin/env python3
"""Welche Plaene mit drei Marken (build/mac/reihe_KARTE.txt) lassen sich gut anzielen?   treffbar.py KARTE
   gut = jeder Block hat aus einer Richtung ein Ziel von mindestens 9 x 7 Bildpunkten"""
import sys
from collections import Counter
from drehbuch import Level
k = int(sys.argv[1]); l = Level(13 + k); merk = {}
def gut(c):
    if c in merk: return merk[c]
    for q in range(-185, 186, 10):
        for seite in range(6):
            X, Y = l.punkt(c, seite, l.w + 11 * q)
            if 14 < X < 306 and 12 < Y < 200 and all((h := l.strahl(X + i, Y + j, l.w + 11 * q)) and h[0] == c for i, j in ((0, 0), (4, 0), (-4, 0), (0, 3), (0, -3))): merk[c] = True; return True
    merk[c] = False; return False
P = [z.split() for z in open(f"build/mac/reihe_{k}.txt")]; d = [p for p in P if p[1] == "3"]; g = [p for p in d if all(gut(tuple(map(int, q.split("/")))[:3]) for q in p[5:])]
print(f"Karte {k}: {len(d)} Plaene mit drei Marken, {len(g)} davon gut zu treffen, Ladungen", dict(Counter(len(p) - 5 for p in g)))
for p in sorted(g, key=lambda p: (len(p), -int(p[0])))[:8]: print(f"  {int(p[0]) * 100:,} EUR  Kette {p[2]}  {','.join(p[5:])}")
