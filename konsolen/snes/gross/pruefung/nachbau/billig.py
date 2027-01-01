#!/usr/bin/env python3
"""Der schlaue Spieler: alle billigen Wege durchprobieren. billig.py [LEVEL ...]   Findet Siege unter der Grenze "sparsam" und Siege ohne den Gedanken des Levels.
Sätze: jede einzelne Ladung, jeder einzelne Schuss, 1 bis 2 Bloecke mit dem Hammer, Ladung + 1 Hammerblock. Nur Bloecke, die man sehen kann (freie Seite oder Oberseite)."""
import random, sys
from nb import *
N = int(os.environ.get('N', 1500)); rr = random.Random(5)
l = level.level(); level.tabelle(l); nur = [int(a) for a in sys.argv[1:]] or range(1, 15)
for v in l:
    if v['nr'] not in nur: continue
    t = v['werkzeug']; da = lambda x, y, z: 0 <= x < 10 and 0 <= z < 10 and 0 <= y < 8 and v['b'][x + 10 * (z + 10 * y)]
    um = ((-1, 0, 1), (1, 0, 0), (0, -1, 3), (0, 1, 2)); o = [(x, y, z) for y in range(8) for z in range(10) for x in range(10) if da(x, y, z)]
    frei = {c: [r for dx, dz, r in um if not da(c[0] + dx, c[1], c[2] + dz)] for c in o}; o = [c for c in o if frei[c] or not da(c[0], c[1] + 1, c[2])]; z = [('ZUEND',)]; p = []
    if t['ladung']: p += [[('L', *c, 1)] + z for c in o]
    if t['kanone']: p += [[('K', *c, r)] + [('RUHE',)] for c in o for r in frei[c]]
    w = [c for c in o if frei[c] and c[1] < 4]
    if t['hammer'] >= 2: p += [[('H', *c, 2)] + [('RUHE',)] for c in w]
    if t['hammer'] >= 4: q = [[('H', *a, 2), ('H', *b, 2), ('RUHE',)] for i, a in enumerate(w) for b in w[i + 1:]]; p += rr.sample(q, min(N, len(q)))
    if t['ladung'] and t['hammer'] >= 2: q = [[('H', *a, 2), ('L', *b, 1)] + z for a in w for b in w if a != b]; p += rr.sample(q, min(N, len(q)))
    if t['ladung'] >= 2: q = [[('L', *a, 1), ('L', *b, 1)] + z for i, a in enumerate(w) for b in w[i + 1:]]; p += rr.sample(q, min(N, len(q)))
    e = laufe([v], [zeile(1, s) for s in p]); g = sorted([(x['kosten'], not (x['nb'] == 0 and not x['band']), -x['gef'], i) for i, x in enumerate(e) if x['ergebnis'] == 1])
    unter = [a for a in g if a[0] < t['sparsam']]; drei = [a for a in unter if not a[1]]; gleich = [a for a in g if a[0] <= t['sparsam'] and not a[1]]
    print(f"Level {v['nr']:2d}: {len(p)} Wege, {len(g)} siegen, drei Sterne {len(gleich)}, unter sparsam {t['sparsam']}: {len(unter)}, davon Nachbar heil {len(drei)}; Kosten der billigsten {g[0][0] if g else '-'}")
    for k, nb, gf, i in (drei or unter)[:3] + gleich[:2]: print('    ', k, 'gef', -gf, 'heil' if not nb else 'Nachbar', p[i][:-1], e[i]['wohin'][:60])
