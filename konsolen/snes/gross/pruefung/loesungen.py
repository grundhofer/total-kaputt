#!/usr/bin/env python3
"""Schreibt loesungen.lua: Loesungen und Fallen aller Level als Schlaege fuer den Prueffuss des Spiel-ROMs. Wartezeiten in Bildern.
Dazu in schritte dieselben Loesungen fuer den Spieler am Pad (plaene/partie.lua)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import level
H = 2 * int(os.environ.get('BL_ABSTAND', 9))      # Bilder zwischen zwei Hammerschlaegen; 9 Ticks wie auf dem Rechner (lauf.c)
o = ['return {']
for l in level.level():
    for n, plan in l['plan']:
        t = 0; z = []; lad = []
        for s in plan:
            if s[0] == 'H':
                for i in range(s[4]): z.append((t, 4, *s[1:4], 3)); t += H
                t += 16
            elif s[0] == 'K': t += 60; z.append((t, 2, *s[1:5])); t += 24
            elif s[0] == 'L': lad.append(s); t += 20
            elif s[0] == 'ZUEND':
                t += 20
                for st in range(1, 5):
                    for i, c in enumerate(c for c in lad if c[4] == st): z.append((t + i * 2, 3, *c[1:4], 3))
                    t += 90
                lad = []
            elif s[0] in 'SP': t += 30                       # Seil und Stuetze gibt es nur am Pad (plaene/partie.lua)
            else: z.append((t, 0, 0, 0, 0, 0))          # RUHE: warten, bis alles ruht
        o.append(f' {{level={l["nr"]},name="{n}",soll={l["werkzeug"]["ziel"]},feuer={"true" if l["feuer"] else "false"},' + ','.join('{%d,%d,%d,%d,%d,%d}' % v for v in z) + ',schritte={' + ','.join('{"%s"%s}' % (s[0], ''.join(',%d' % v for v in s[1:])) for s in plan) + '}},')
open(sys.argv[1], 'w').write('\n'.join(o) + '\n}\n')
