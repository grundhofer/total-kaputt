#!/usr/bin/env python3
"""Liest die SNES-Level aus level/LISTEN.md (eigene Fassung). level.py c ZIEL.h -> Kopfdatei fuer den Rechner;
als Modul: level() -> Liste. Grundlage fuer Pruefstand und ROM, keine zweite Fassung der Baulisten."""
import os, re, subprocess, sys, tempfile
hier = os.path.dirname(os.path.abspath(__file__)); quelle = os.path.join(hier, '../level')
NX, NY, NZ = 10, 8, 10
BAND = 1                                                          # LV_BAND in level/level.h
DINGTEXT = 'SCHORNSTEIN LADEN GASTANK WASSERTURM KIOSK AUTO TANKWAGEN HAUS HALLE LAGER BUS KESSEL'.split()
ST = {'.': 0, 'Z': 1, 'H': 2, 'B': 3, 'G': 4}
def be(t):
    m = re.fullmatch(r'(-?\d+)(?:-(-?\d+))?', t); a = int(m[1]); return a, int(m[2]) if m[2] is not None else a
DING = {'BAU': 0, 'ZIEL': 1, 'SACHE': 2, 'TANK': 3, 'WAGEN': 4}     # wie D_... in spiel/spielarten.h
def level(konsole='SNES'):
    aus = []
    for n in ('LISTEN.md', 'ZUSATZ.md'): aus += lies(open(os.path.join(quelle, n), encoding='utf8').read(), konsole)
    return aus
def lies(text, konsole='SNES'):
    aus = []; akt = None
    for z in text.split('## Anhang')[1].split('```')[1].splitlines():
        z = z.strip()
        if not z: continue
        if z[0] == '@':
            t = z[1:].split(); akt = None
            if t[1] == konsole:
                akt = dict(nr=int(t[0]), name=t[2], feuer='feuer' in t, ladung3='ladung3' in t, b=[0] * 800, n=[], plan=[]); aus.append(akt)
            continue
        if not akt: continue
        m = re.match(r'([A-Z]):\s*(.*)', z)
        if m:
            s = []
            for w in m[2].split(','):
                q = w.split()
                if q[0] in ('ZUEND', 'RUHE'): s.append((q[0],)); continue
                xs, ys, zs = [be(v) for v in q[1].split('/')]
                for y in range(ys[0], ys[1] + 1):
                    for zz in range(zs[0], zs[1] + 1):
                        for x in range(xs[0], xs[1] + 1):
                            arg = q[2] if len(q) > 2 else None
                            if q[0] == 'H': s.append(('H', x, y, zz, int(arg[:-1]) if arg else 2))
                            elif q[0] in 'KS': s.append((q[0], x, y, zz, {'x-': 0, 'x+': 1, 'z-': 2, 'z+': 3}[arg]))
                            elif q[0] == 'P': s.append(('P', x, y, zz))
                            else: s.append(('L', x, y, zz, int(arg) if arg else 1))
            akt['plan'].append((m[1], s)); continue
        q = z.split()
        if q[0] == 'T': akt['werkzeug'] = {k: int(v) for k, v in (t.split('=') for t in q[1:])}; continue
        if q[0] == 'SAND': akt['sand'] = z[5:]; continue
        # Nur ZUSATZ.md: START x y z, DREH Blick, BETT x0 x1 z0 z1 (Sandbett), SCHUTZ x y z (bleibt stehen), D Art x y z Preis Zuschlag Name, MARKEN a b c
        if q[0] in ('START', 'BETT', 'MARKEN'): akt[q[0].lower()] = tuple(int(a) for a in q[1:]); continue
        if q[0] == 'DREH': akt['dreh'] = int(q[1]); continue
        if q[0] == 'SCHUTZ': akt.setdefault('schutz', []).append(sum(map(be, q[1:4]), ())); continue
        if q[0] == 'D': akt.setdefault('dinge', []).append((DING[q[1]], sum(map(be, q[2:5]), ()), int(q[5]), int(q[6]), q[7])); continue
        if len(q) != 4: sys.exit(f'FEHLER: Zeile nicht verstanden: {z}')
        w = q[0][0] == 'W' and len(q[0]) > 1; a = q[0][-1]; (x0, x1), (y0, y1), (z0, z1) = map(be, q[1:4])
        if a == 'N': akt['n'].append((x0, x1, y0, y1, z0, z1)); continue
        for y in range(y0, y1 + 1):
            for zz in range(z0, z1 + 1):
                for x in range(x0, x1 + 1):
                    if not w or x in (x0, x1) or zz in (z0, z1): akt['b'][x + NX * (zz + NZ * y)] = ST[a]
    return aus
def tabelle(l):
    """Startkreuz, Blick und Sandbett aus level/level_snes.c (dort aus denselben Listen gerechnet)"""
    t = open(os.path.join(quelle, 'level_snes.c'), encoding='utf8').read(); z = t.split('const LvLevel LV[LV_ANZAHL] = {')[1]
    for v in l:
        if 'start' in v: v['sandbett'] = [v['bett']] if 'bett' in v else []; continue      # aus ZUSATZ.md
        q = re.search(r'\{[^{}]*WEG\(%d\),([^{}]*)\}' % v['nr'], z)[1]; q = [int(a) for a in q.split(',')]     # kern_x, kern_z, hammer, kanone, ladung, zuend, radius, feuer, ziel, sparsam, start x y z, winkel, neigung, abstand, blick x y z, (abstand) dreh
        w = v['werkzeug']; soll = [w['hammer'], w['kanone'], w['ladung'], w.get('zuendungen', 0), 3 if v['ladung3'] else 5, v['feuer'], w['ziel'], w['sparsam']]
        if [int(a) for a in q[2:10]] != [int(a) for a in soll]: sys.exit(f"FEHLER: level_snes.c passt nicht zu LISTEN.md, Level {v['nr']}: {q[2:10]} {soll}.")
        v['start'] = (q[10] - q[0], q[11], q[12] - q[1])
        v['dreh'] = q[-4]; v['bloecke'], v['masse'] = q[-3], q[-2]
        v['sandbett'] = [tuple(int(a) - o for a, o in zip(m.split(','), (q[0], q[0], q[1], q[1]))) for m in re.findall(r'\{([-\d, ]+)\}', re.search(r'sand%d\[\] = \{(.*?)\};' % v['nr'], t, re.S)[1])]
def baustellen(l):
    """Absperrband: je Level 128 Byte, gerechnet von lv_baustelle() aus level.c selbst"""
    with tempfile.TemporaryDirectory() as o:
        n = os.path.join(o, 'b'); subprocess.run(['clang', '-w', '-DST_PROFIL=1', '-DLV_OHNE_WEGE', '-I', os.path.join(hier, '../../../../kern/include'), '-I', quelle, '-o', n] + [os.path.join(quelle, f) for f in ('baustelle.c', 'level.c', 'level_snes.c')], check=True)
        b = subprocess.run([n], check=True, stdout=subprocess.PIPE).stdout
    for i, v in enumerate(l): v['band'] = b[i * 128:i * 128 + 128] if len(b) >= i * 128 + 128 else band(v)
def band(v):
    """dieselbe Regel wie lv_baustelle() fuer die Haeuser aus ZUSATZ.md: ein Block (LV_BAND) um das Haus, dazu das Sandbett"""
    k = {(i % 10 + a, i // 10 % 10 + b) for i, s in enumerate(v['b']) if s for a in range(-BAND, BAND + 1) for b in range(-BAND, BAND + 1)}; o = bytearray(128)
    for d in range(-8, 24):
        for X in range(-8, 24):
            x, z = X - 1, 10 - d
            if 'dinge' not in v and ((x, z) in k or any(a <= x <= b and c <= z <= e for a, b, c, e in v['sandbett'])): o[(d + 8) * 4 + (X + 8 >> 3)] |= 1 << (X + 8 & 7)
    return bytes(o)
def zusatzkopf(v, w=None):
    """Kopf ab K_STUETZE (180), siehe spiel/welt.h. Texte der Dinge: Nummer in TEXTE"""
    t = v['werkzeug']; o = bytearray(220 + 12 * len(v.get('dinge', ()))); s = v.get('schutz', []); d = v.get('dinge', []); o[0] = t.get('stuetzen', 0); o[1] = t.get('seile', 0); o[2] = len(s)
    if len(s) > 2 or len(d) > 16: sys.exit(f"FEHLER: Level {v['nr']}: zu viele Kaesten oder Dinge")
    for i, k in enumerate(s): o[3 + 6 * i:9 + 6 * i] = bytes(k)
    if s: n = sum(bool(v['b'][x + 10 * (z + 10 * y)]) for a, b, c, e, f, g in s for y in range(c, e + 1) for z in range(f, g + 1) for x in range(a, b + 1)); o[16:18] = n.to_bytes(2, 'little')
    if d:
        for i, m in enumerate(v['marken']): o[4 + 2 * i:6 + 2 * i] = m.to_bytes(2, 'little')
        o[20] = len(d)
        for i, (art, k, preis, zu, name) in enumerate(d): o[21 + 12 * i:33 + 12 * i] = bytes([art] + [a & 255 for a in k] + [preis]) + zu.to_bytes(2, 'little') + bytes([DINGTEXT.index(name), 0])
    return bytes(o)
def innen(b, x, d): return -8 <= x < 24 and -8 <= d < 24 and b[(d + 8) * 4 + (x + 8 >> 3)] >> (x + 8 & 7) & 1
def c(ziel):
    l = level(); A = {'H': 0, 'K': 1, 'L': 2, 'ZUEND': 3, 'RUHE': 4}
    with open(ziel, 'w') as f:
        f.write('/* erzeugt von level.py */\ntypedef struct { signed char a, x, y, z, w; } Schritt;\ntypedef struct { char n; int anz; const Schritt *s; } Plan;\ntypedef struct { const char *name; int feuer, ladung3; unsigned char b[800]; int nn; signed char n[8][6]; int np; Plan p[10]; } Level;\n')
        for i, v in enumerate(l):
            for n, s in v['plan']: f.write(f'static const Schritt S{i}{n}[] = {{' + ','.join('{%d,%s}' % (A[t[0]], ','.join(map(str, t[1:])) or '0') for t in s) + '};\n')
        f.write('static const Level LEVEL[] = {\n')
        for i, v in enumerate(l):
            f.write('{"%s",%d,%d,{%s},%d,{%s},%d,{%s}},\n' % (v['name'], v['feuer'], v['ladung3'], ','.join(map(str, v['b'])), len(v['n']), ','.join('{%d,%d,%d,%d,%d,%d}' % t for t in v['n']), len(v['plan']), ','.join("{'%s',%d,S%d%s}" % (n, len(s), i, n) for n, s in v['plan'])))
        f.write('};\n')
if __name__ == '__main__':
    if sys.argv[1:2] == ['c']: c(sys.argv[2])
    else:
        for v in level(): print(v['nr'], v['name'], sum(map(bool, v['b'])), 'Bloecke', v['n'], [n for n, _ in v['plan']])
