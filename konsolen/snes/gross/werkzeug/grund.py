"""Fester Hintergrund: Boden, Strasse, Sandbett, ferne Haeuser, Skyline. Je Dreieck des Bildes eine Kachel, hell und beschattet.
Vier Blickrichtungen: v-mal (x, d) -> (d, 16 - x). Blick 0 zeigt vorn und rechts, 1 links und vorn, 2 hinten und links, 3 rechts und hinten."""
from welt import *
S0, SN = -20, 54                                                # Halbzeilen -20..33
OY = 72
def vor(v, x, d):
    """Lage im Bildgitter (Blick 0) -> Lage beim Blick v"""
    for _ in range(v): x, d = d, 16 - x
    return x, d
def zurueck(v, x, d):
    for _ in range(v): x, d = 16 - d, x
    return x, d
def boden(x, d):
    """-> (art, var) des Bodens in der Lage von Blick 0; var bei 'rinne' und 'strich': Richtung (dx, dd)"""
    if 12 <= d <= 16 or 18 <= x <= 22:
        if 12 <= d <= 16 and 18 <= x <= 22: return 'asphalt', 0
        if d == 14 and x % 4 < 2: return 'strich', (1, 0)
        if x == 20 and d % 4 < 2: return 'strich', (0, 1)
        if d == 12 or x == 18: return 'rinne', (0, -1) if d == 12 else (-1, 0)
        return 'asphalt', rnd(x, d) & 1
    if d in (11, 17) or x in (17, 23): return 'gehweg', (x + d) & 1
    if x == 11 or (x == 12 and d > 5): return 'gehweg', (x + d) & 1
    if 1 <= x <= 10 and 1 <= d <= 10: return 'platte', 0
    if x < 1 and d in (-4, -5): return 'asphalt', 0
    if x in (-3, -4) and -3 <= d <= 10 or d in (-3, -2) and -4 <= x <= 16: return 'gehweg', (x + d) & 1       # Weg hinter und neben dem Grundstueck
    return 'wiese', rnd(x, d, 3) % 3
def boden_sicht(v, X, D, sand=()):
    """wie boden(), aber fuer eine Zelle im Bild beim Blick v; Richtungen mitgedreht"""
    x, d = zurueck(v, X, D)
    for x0, x1, z0, z1 in sand:                                    # Sandbett in Kernzellen
        if x0 <= x - 1 <= x1 and z0 <= 10 - d <= z1:
            r = [(dx, dd) for dx, dd in ((-1, 0), (0, -1), (1, 0), (0, 1)) if not any(p0 <= x + dx - 1 <= p1 and q0 <= 10 - d - dd <= q1 for p0, p1, q0, q1 in sand)]
            rand = 0
            for dx, dd in r:
                a, c = vor(v, x + dx, d + dd); rand |= 1 << [(-1, 0), (0, -1), (1, 0), (0, 1)].index((a - X, c - D))
            return 'sand', rand
    b, var = boden(x, d)
    if b in ('rinne', 'strich'):
        a, c = vor(v, x + var[0], d + var[1]); var = (a - X, c - D)
    return b, var
def btex(b, var, u, v, x, d):
    r = rnd(u + (x & 1) * 8, v + (d & 1) * 8, 5)
    if b == 'asphalt': return 10 + (r < 28), 1
    if b == 'strich': return (13 if 2 < (v if var[0] else u) < 5 else 10 + (r < 28)), 1
    if b == 'rinne':
        q = v if var[1] else u; q = 7 - q if var[0] + var[1] > 0 else q
        return (12 if q == 0 else 14 if q == 1 else 10 + (r < 28)), 1
    if b == 'gehweg': return (11 if u == 7 or v == 7 else 13 if (r < 24) else 12), 1
    if b == 'platte':                                              # Bodenplatte des Grundstuecks: Beton, Fugen alle zwei Bloecke, Flecken
        if (u == 7 and x & 1 == 0) or (v == 7 and d & 1 == 0): return 10, 1
        q = rnd(x * 2 + u // 4, d * 2 + v // 4, 7)
        return (10 if q < 26 and r < 150 else 12 if r < 34 else 11), 1
    if b == 'sand':                                                # geharkter Sand in den Putzfarben der Palette 7; Rand dunkel
        if any(var >> i & 1 and q == 0 for i, q in enumerate((u, v, 7 - u, 7 - v))): return 2, 7
        h = rnd(u, v, 9)
        return (5 if h < 34 else 3 if h < 70 or (u + 2 * v) % 8 == 0 else 4), 7
    q = rnd(u // 2 + (x & 1) * 4, v // 2 + (d & 1) * 4, var)
    c = 8 if q > 70 else 7
    if r < 20: c = 9
    if var == 2 and r > 249: c = 5
    return c, 7

def ferne_haeuser():
    """Zusatzwelt hinter und neben dem Gitter: je Haus {(x,d,h): (art-aehnlich)}"""
    alle = []
    def haus(x0, d0, b, t, h, stil):
        z = {}; alle.append(z)
        for x in range(b):
            for d in range(t):
                for i in range(h): z[x0 + x, d0 + d, i] = ('dach', stil) if i == h - 1 else ('wand', stil + ((x if d == t - 1 else d) & 1) * 2 + (i & 1) * 4)
    for a in ((-8, 6, 4, 4, 4, 0), (-7, 0, 3, 4, 3, 1), (-9, 12, 5, 3, 3, 1), (-3, -8, 3, 3, 2, 1), (-13, 3, 3, 3, 5, 0),
              (2, -6, 3, 3, 2, 0), (8, -6, 4, 4, 3, 1), (14, -7, 3, 4, 4, 0), (20, -5, 3, 3, 4, 1), (20, 0, 4, 4, 3, 0), (-14, 11, 4, 4, 4, 0), (-13, 16, 4, 4, 3, 1)):
        haus(*a)
    return alle
def ferntex(was, art, u, v):
    stil = was[1]; fl = OBEN if art < 2 else LINKS if art < 4 else RECHTS
    if was[0] == 'dach':
        if fl == OBEN: return 5 if stil & 1 else 4
        return 4 if fl == LINKS else 2
    b = (4 if stil & 1 else 3) - (2 if fl == RECHTS else 0)
    if 2 <= u <= 5 and 1 <= v <= 5: return 14
    return max(1, b)

SKY = {}
def skyline():
    """Bildpunkte der fernen Stadt: {(X,Y): Farbe in Palette 4}"""
    if SKY: return SKY
    import random
    z = random.Random(11)
    for schicht, (farbe, grund, hoch) in enumerate(((13, 78, 46), (12, 80, 34), (11, 82, 22))):
        x = -4
        while x < 256:
            b = z.choice((8, 12, 16, 16, 20)); h = int(hoch * (.35 + .65 * z.random()))
            for X in range(max(0, x), min(256, x + b)):
                sp = 5 if schicht < 2 and h > hoch * .8 and X - x == b // 2 else 0
                for Y in range(grund - h - sp, 104):
                    c = farbe
                    if Y > grund - h + 2 and (X - x) % 4 == 1 and Y % 5 == 2 and z.random() < (.10, .22, .34)[schicht]: c = 15
                    SKY[X, Y] = c
            x += b + z.choice((0, 0, 2, 4))
    return SKY

def sockel(c, s, fuss):
    """Ueber dem Rand des fernen Bodens: Haeuser reichen weiter hinunter, sonst schweben sie vor der Stadt"""
    L = (c + s) % 2 != 0; k = c + 1 if L else c; x0 = (s + 2 + k) // 2; d0 = (s + 2 - k) // 2
    for h in range(-1, -14, -1):
        for x, d, art in (((x0+h-1, d0+h, 4), (x0+h-1, d0+h-1, 3)) if L else ((x0+h, d0+h-1, 2), (x0+h-1, d0+h-1, 5))):
            if (x, d) in fuss:
                k = [0] * 64
                for p, u, w in PUNKTE[art]: k[p] = ferntex(('wand', fuss[x, d] & 3 | (h & 1) * 4), art, u, w)
                return bytes(k), 4, bytes(k), 4
    return None

# ---- Absperrband: laeuft genau um die Flaeche, in der Schutt liegen darf (lv_baustelle), auf Pfosten alle zwei Bloecke. Gerissen haengt es von den Pfosten und liegt am Boden
B_ROT, B_WEISS, B_PFOSTEN = 0, 1, 2
B_FARBE = {1: (3, 15, 14), 7: (11, 15, 14), 4: (2, 13, 14)}           # je Palette: rot, weiss, Pfosten
HEIL = (7, 7, 6, 6, 6, 5, 5, 5, 5, 5, 5, 6, 6, 6, 7, 7); RISS = (7, 6, 4, 2, 1, 0, 1, None, None, None, None, 0, 1, 3, 5, 7)      # Hoehe des Bands zwischen zwei Pfosten
def absperrband(v, innen, gerissen):
    """-> {(Bild-x, Bild-y): was}. innen(x, d) in Blick 0. Ecke (x, d) liegt im Bild bei 128 + 8 (x - d), OY + 4 (x + d)"""
    aus = {}; da = lambda X, D: innen(*zurueck(v, X, D)); pf = set(); hoehe = RISS if gerissen else HEIL
    for D in range(-8, 26):
        for X in range(-8, 26):
            if da(X, D) != da(X - 1, D): kante = (X, D, 0, 1)           # Kante zwischen zwei Feldern: von der Ecke aus nach +d oder +x
            else: kante = None
            for k in ([kante] if kante else []) + ([(X, D, 1, 0)] if da(X, D) != da(X, D - 1) else []):
                x, d, dx, dd = k; sx, sy = 128 + 8 * (x - d), OY + 4 * (x + d); q = x if dx else d
                for t in range(8):
                    h = hoehe[t + 8 * (q & 1)]
                    if h is None: continue
                    a = sx + t if dx else sx - 1 - t; b = sy + t // 2
                    for i in (0, 1): aus.setdefault((a, b - h - i), B_ROT if t & 4 else B_WEISS)
                for e, w in (((x, d), q), ((x + dx, d + dd), q + 1)):
                    if not w & 1 or (da(e[0], e[1]) + da(e[0] - 1, e[1]) + da(e[0], e[1] - 1) + da(e[0] - 1, e[1] - 1)) & 1: pf.add(e)
    for x, d in pf:
        for i in range(9): aus[128 + 8 * (x - d), OY + 4 * (x + d) - i] = B_PFOSTEN
    return aus

GRENZE = 1                                                      # Halbzeile, ab der ferner Boden beginnt
def grund(v=0, sand=(), band=()):
    """-> {(c,s): (kachel_hell, pal, kachel_dunkel, pal)} fuer Blick v"""
    z = {}; fuss = {}
    strasse = lambda X, D: boden(*zurueck(v, X, D))[0] in ('asphalt', 'strich', 'rinne')
    for teile in ferne_haeuser():                                   # ferne Haeuser stehen im Bild fest; was dort auf einer Strasse stuende, entfaellt
        if v and any(strasse(x, d) for x, d, h in teile): continue
        z.update(teile); fuss.update({(x, d): was[1] for (x, d, h), was in teile.items() if was[0] == 'wand'})
    aus = {}; sky = skyline()
    for s in range(S0, S0 + SN):
        for c in range(-16, 16):
            t = None
            for x, d, h, art in folge(c, s):
                if 1 <= x < N and 1 <= d < N and h >= 0: continue
                if h >= 0:
                    was = z.get((x, d, h))
                    if was:
                        k = [0] * 64
                        for p, u, w in PUNKTE[art]: k[p] = ferntex(was, art, u, w)
                        t = (bytes(k), 4, bytes(k), 4); break
                else:
                    halb = (c + s) % 2 == 0
                    if s < GRENZE + (rnd(c // 2, 9) & 1) * 2 and not (1 <= x < N and 1 <= d < N):
                        t = sockel(c, s, fuss); break
                    b, var = boden_sicht(v, x, d, sand); k = [0] * 64; e = [0] * 64
                    da = [p for p, _, _ in PUNKTE[1 if halb else 0] if (128 + 8 * c + p % 8, OY + 4 * s + p // 8) in band]
                    fern = s < 10 and (x < 1 or d < 1) and b != 'sand'
                    if da: x, d = 1, 1; var = 0 if b in ('wiese', 'sand') else var       # unter dem Band ein ruhiger Boden: sonst braeuchte jedes Feld eine eigene Kachel
                    for p, u, w in PUNKTE[1 if halb else 0]:
                        f, pal = btex(b, var, u, w, x, d)
                        if fern: f, pal = {10: 1, 11: 2, 12: 3, 13: 4}.get(f, f) if b != 'wiese' else (9 if f > 7 else 8), 4
                        k[p] = f; e[p] = max(1, f - 2) if b == 'sand' else dunkler(f) if pal == 7 else f
                    for p in da: k[p] = e[p] = B_FARBE[pal][band[128 + 8 * c + p % 8, OY + 4 * s + p // 8]]
                    t = (bytes(k), pal, bytes(e), 2 if pal == 1 else pal)
            if t is None:
                k = [0] * 64
                for p, u, w in PUNKTE[1 if (c + s) % 2 == 0 else 0]:
                    k[p] = sky.get((128 + 8 * c + p % 8, OY + 4 * s + p // 8), 0)
                t = (bytes(k), 4, bytes(k), 4)
            aus[c, s] = t
    return aus
