#!/usr/bin/env python3
"""Nachbau des SNES-Spiels bedienen. nb.py [LISTE] [LEVEL ...]   spielt alle Wege (ohne LISTE: level/LISTEN.md). Als Modul: baue(), laufe()."""
import json, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
hier = os.path.dirname(os.path.abspath(__file__)); G = os.path.join(hier, '../..'); sys.path.insert(0, os.path.join(hier, '..')); sys.path.insert(0, os.path.join(G, 'werkzeug'))
import level
from arten import *
KERNE = int(os.environ.get('BL_KERNE', 4))
def idx(x, d, h): return h << 8 | d << 4 | x
def satz(v):                                                      # wie tafeln.satz(), aber ohne Stil: Arten nur nach dem Baustoff
    p = os.path.join(G, 'build/spiel/saetze/%02d_satz.bin' % v['nr'])
    if not v.get('roh') and os.path.exists(p): return open(p, 'rb').read().ljust(0x1A00, b'\0')
    w = [0] * 4096; art = {1: WAND, 2: HOLZ, 3: BETON, 4: F_OL}
    for i, s in enumerate(v['b']):
        if s: w[idx(i % 10 + 1, 10 - i // 10 % 10, i // 100)] = art.get(s, WAND2)
    for x0, x1, y0, y1, z0, z1 in v['n']:
        for y in range(y0, y1 + 1):
            for z in range(z0, z1 + 1):
                for x in range(x0, x1 + 1):
                    if 1 <= x + 1 <= 15 and 1 <= 10 - z <= 15 and not (0 <= x < 10 and 0 <= z < 10 and y < 8 and v['b'][x + 10 * (z + 10 * y)]): w[idx(x + 1, 10 - z, y)] = PUTZ
    nb = sum(a == PUTZ for a in w)
    for y in range(10):
        for q in range(16): w[idx(0, q, y)] = w[idx(q, 0, y)] = 255
    t = v['werkzeug']; n = sum(map(bool, v['b'])); m = sum((0, 16, 4, 20, 2, 2)[b] for b in v['b']); sx, sy, sz = v.get('start', (5, 1, 3)); R = [0] * 32
    for a, g in ((WAND, 0), (HOLZ, 2), (DACH, 2), (BETON, 1)): R[a] = g << 6
    return (bytes(w[:2560]) + bytes(2560) + bytes(v['b']) + bytes([n & 255, n >> 8, v['nr'], 3 if v['ladung3'] else 5, t['hammer'], t['kanone'], t['ladung'], t.get('zuendungen', 0), v['feuer'], t['ziel'], t['sparsam'], v.get('dreh', 0)])
        + idx(sx + 1, 10 - sz, sy).to_bytes(2, 'little') + nb.to_bytes(2, 'little') + m.to_bytes(2, 'little') + bytes(2) + v.get('band', bytes(128)) + bytes(R) + level.zusatzkopf(v)).ljust(0x1A00, b'\0')
def baue(ziel=None):
    ziel = ziel or os.path.join(G, 'build/nachbau'); os.makedirs(ziel, exist_ok=True); exe = os.path.join(ziel, 'spieler'); src = [os.path.join(G, d, f) for d in ('spiel', 'kern', 'pruefung/nachbau') for f in os.listdir(os.path.join(G, d))]
    if not os.path.exists(exe) or any(os.path.getmtime(f) > os.path.getmtime(exe) for f in src): subprocess.run([os.path.join(hier, 'bauen.sh'), exe], check=True)
    return exe
NR = {'H': 0, 'K': 1, 'L': 2, 'ZUEND': 3, 'RUHE': 4, 'S': 5, 'P': 6}
def zeile(l, plan, budget=100, streu=0, saat=1, ende=4000, art='k'):
    w = '=' + ''.join('%d,%d,%d,%d,%d,%d;' % ((NR[s[0]],) + ((0,) * 5 if len(s) < 4 else (s[1], s[2], s[3], s[4] if s[0] in 'KS' else 4 if s[0] == 'P' else 3, s[4] if s[0] in 'HL' else 0))) for s in plan)
    return f'{l} {w} {budget} {streu} {saat} {art} 0 0 {ende}'
def laufe(levels, zeilen, exe=None, kerne=KERNE):
    """levels: Liste von Leveln; das Feld l in zeile() ist der Platz darin + 1"""
    exe = exe or baue()
    with tempfile.TemporaryDirectory() as o:
        open(o + '/haeuser.bin', 'wb').write(b''.join(satz(v) for v in levels).ljust(0x1A00 * 64, b'\0'))
        for n, g in (('blick.bin', 0x1000), ('vektoren.bin', 0x10000)): open(f'{o}/{n}', 'wb').write(open(os.path.join(G, 'build/spiel', n), 'rb').read().ljust(g, b'\0'))
        teile = [zeilen[i::kerne] for i in range(kerne)]
        def los(t): return [json.loads(z) for z in subprocess.run([exe, o], input='\n'.join(t) + '\n', text=True, capture_output=True, check=True).stdout.splitlines()] if t else []
        with ThreadPoolExecutor(kerne) as p: e = list(p.map(los, teile))
    aus = [None] * len(zeilen)
    for i, t in enumerate(e): aus[i::kerne] = t
    return aus
if __name__ == '__main__':
    l = level.level(); level.tabelle(l) if len(sys.argv) < 2 or not os.path.exists(sys.argv[1]) else None; nur = [int(a) for a in sys.argv[1:] if a.isdigit()]
    l = [v for v in l if not nur or v['nr'] in nur]; a = [(i, n, s) for i, v in enumerate(l) for n, s in v['plan']]
    for (i, n, s), e in zip(a, laufe(l, [zeile(i + 1, s) for i, n, s in a])):
        v = l[i]; print(f"{v['nr']:2d}{n} gef {e['gef']:3d} (Ziel {v['werkzeug']['ziel']}) kosten {e['kosten']:2d}/{v['werkzeug']['sparsam']} nb {e['nb']} erg {e['ergebnis']} heil {e['heil']} {e['wohin']}")
