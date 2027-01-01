#!/usr/bin/env python3
"""Schadenskarten im Nachbau: schaden.py NR   probiert viele Ladungssaetze und zeigt die Verteilung des Betrags. schaden.py NR gleich   gleiche Ladungen, andere Reihenfolge und Wartezeit: gleicher Betrag?"""
import itertools, random, sys
from nb import *
def karte(nr): return next(v for v in level.level() if v['nr'] == nr)
def orte(v):
    """Bloecke des Ziels, die man sehen kann"""
    da = lambda x, y, z: 0 <= x < 10 and 0 <= z < 10 and 0 <= y < 8 and v['b'][x + 10 * (z + 10 * y)]; o = []
    for art, (x0, x1, y0, y1, z0, z1), *_ in v['dinge']:
        if art == 1: o += [(x, y, z) for y in range(y0, y1 + 1) for z in range(z0, z1 + 1) for x in range(x0, x1 + 1) if da(x, y, z) and not all((da(x-1,y,z), da(x+1,y,z), da(x,y,z-1), da(x,y,z+1)))]
    return o
def zufallsplan(v, r, n): 
    o = orte(v); k = r.sample(o, r.randint(1, n)); return [('L', *c, r.randint(1, 4)) for c in k] + [('ZUEND',)]
def spiele(v, plaene, streu=0, saat=1): return laufe([v], [zeile(1, p, art='d', streu=streu, saat=saat, ende=6000) for p in plaene])
if __name__ == '__main__':
    v = karte(int(sys.argv[1])); r = random.Random(7); n = v['werkzeug']['ladung']
    if sys.argv[2:3] == ['gleich']:
        p = [zufallsplan(v, r, n) for _ in range(60)]; a = spiele(v, p); b = spiele(v, [r.sample(q[:-1], len(q) - 1) + q[-1:] for q in p], 40, 9)
        print('gleich', sum(x['geld'] == y['geld'] for x, y in zip(a, b)), 'von', len(p)); sys.exit()
    p = [zufallsplan(v, r, n) for _ in range(int(sys.argv[2]) if len(sys.argv) > 2 else 600)]; e = spiele(v, p); s = sorted(zip([x['geld'] for x in e], range(len(p))), reverse=True); g = [x for x, _ in s]
    print('Betrag: Spitze', g[0], 'obere 1 %', g[len(g) // 100], '10 %', g[len(g) // 10], 'Mitte', g[len(g) // 2], 'unten 10 %', g[-len(g) // 10], '; Laufzeit hoechstens', max(x['t'] for x in e), 'Takte, ohne Ende', sum(not x['ergebnis'] for x in e))
    print('ganz zerstoert je Ding %:', [(d[4], round(100 * sum(x['da'][i][3] for x in e) / len(e))) for i, d in enumerate(v['dinge'])], 'Bloecke', [x[0] for x in e[0]['da']])
    for g, i in s[:4] + s[len(s) // 2:len(s) // 2 + 2] + s[-2:]: print(g, p[i][:-1], [x[1] for x in e[i]['da']], e[i]['wohin'])
