"""Kleidet die Level aus level/LISTEN.md ein: aus Stoffen werden Zellbilder, dazu Innenraeume und Nachbarn.
Kein Block kommt dazu oder faellt weg; nur Zubehoer auf dem Dach (Attika, Kamin, Klima) steht ausserhalb des Kerns und faellt mit seinem Block.

Umrechnung Kern -> Bild: x+1, d = 10-z (vorn = grosses d), h = y."""
import os, sys
from welt import *
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'pruefung'))
import level
_ZIEGEL, _HOLZ, _BETON, _GLAS = 1, 2, 3, 4
SATZ = 0x1800                                                   # je Level: Zellen 2560, Raum 2560, Stoffe 800, Bloecke (2), Nummer, Radius der Ladung
def zelle(x, y, z): return idx(x + 1, 10 - z, y)

def aussen(da):
    """Luftzellen, die mit draussen verbunden sind (Flut ueber das Raster mit Rand)"""
    offen = [(-1, 0, -1)]; weg = set(offen)
    while offen:
        x, y, z = offen.pop()
        for n in ((x+1,y,z), (x-1,y,z), (x,y+1,z), (x,y-1,z), (x,y,z+1), (x,y,z-1)):
            if n in weg or not (-1 <= n[0] <= 10 and 0 <= n[1] <= 8 and -1 <= n[2] <= 10) or da(*n): continue
            weg.add(n); offen.append(n)
    return weg

def fenster(l):
    """Lage der zwei Zellen breiten Fenster in einer Wand mit l Zellen"""
    return {4: (1,), 5: (1,), 6: (1, 3), 7: (1, 4), 8: (1, 5), 9: (1, 4, 6), 10: (1, 4, 7)}.get(l, ())

def kleide(v):
    """-> (zellen, raum, bloecke)"""
    b = v['b']; w = [0] * 4096; raum = [0] * 4096
    da = lambda x, y, z: b[x + 10 * (z + 10 * y)] if 0 <= x < 10 and 0 <= y < 8 and 0 <= z < 10 else 0
    draussen = aussen(da); hoch = max(y for y in range(8) for z in range(10) for x in range(10) if da(x, y, z))
    def wand(y, x, z):
        """Laenge der Ziegelwand auf der Aussenseite: (richtung, platz, laenge) oder None"""
        for dx, dz, ux, uz in ((0, -1, 1, 0), (1, 0, 0, 1), (0, 1, 1, 0), (-1, 0, 0, 1)):
            if (x + dx, y, z + dz) not in draussen: continue
            i = 0
            while da(x - ux * (i + 1), y, z - uz * (i + 1)): i += 1
            j = i + 1
            while da(x + ux * (j - i), y, z + uz * (j - i)): j += 1
            if dz > 0 or dx < 0: i = j - 1 - i                    # hinten und links sieht man die Wand andersherum
            return i, j, (dx, dz)
        return None
    def reihen(x, y, z):
        """Hoehe innerhalb des Ziegelgeschosses: (von unten, Geschosshoehe)"""
        u = y
        while u > 0 and da(x, u - 1, z) in (_ZIEGEL, _GLAS): u -= 1
        o = y
        while o < 7 and da(x, o + 1, z) in (_ZIEGEL, _GLAS): o += 1
        return y - u, o - u + 1
    for y in range(8):
        for z in range(10):
            for x in range(10):
                s = da(x, y, z)
                if not s: continue
                rand = any((x + dx, y, z + dz) in draussen for dx, dz in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                a = (ZIEGEL, ZIEGEL, ZIEGEL2, ZIEGEL3)[rnd(x, 9 - z, y) & 3]
                if s == _HOLZ: a = HOLZ if (x + z + y) & 1 else HOLZ2
                elif s == _BETON: a = SIMS if rand and y == hoch else BETON if rand or y < hoch else DACH
                elif s == _GLAS:
                    x0 = x; 
                    while da(x0 - 1, y, z) == _GLAS: x0 -= 1
                    z0 = z
                    while da(x, y, z0 - 1) == _GLAS and x0 == x: z0 -= 1
                    links = (x - x0) % 2 == 0 if da(x - 1, y, z) == _GLAS or da(x + 1, y, z) == _GLAS else (z - z0) % 2 == 0
                    unten, oben = da(x, y - 1, z) == _GLAS, da(x, y + 1, z) == _GLAS
                    if y < 3 and (unten or oben): a = LADEN if oben else MARKISE
                    else: a = (F_OL if links else F_OR) if not oben else (F_UL if links else F_UR)
                else:
                    wd = wand(y, x, z); u, g = reihen(x, y, z)
                    if wd and g >= 3 and wd[1] >= 4 and not any(da(xx, y, z) == _GLAS for xx in range(10)) and not any(da(x, y, zz) == _GLAS for zz in range(10)):
                        i, l, _ = wd; r = u % 4 if g > 4 else u - (g - 3)       # hohe Wand: alle vier Lagen ein Fenster
                        for f in fenster(l):
                            if i in (f, f + 1) and r in (1, 2): a = (F_UL, F_UR, F_OL, F_OR)[(i - f) + 2 * (r - 1)]
                w[zelle(x, y, z)] = a
    for y in range(8):
        for z in range(10):
            for x in range(10):
                if not da(x, y, z) and (x, y, z) not in draussen: raum[zelle(x, y, z)] = 1 + (y > 3)
    # Zubehoer auf dem Dach: nur auf der obersten Lage, wo sie gross genug ist
    dach = [(x, z) for z in range(10) for x in range(10) if da(x, hoch, z)]
    if hoch == 7 and len(dach) > 20:
        for x, z in dach:
            if any(not da(x + dx, hoch, z + dz) for dx, dz in ((1, 0), (-1, 0), (0, 1), (0, -1))): w[zelle(x, 8, z)] = ATTIKA
        xs = sorted({x for x, _ in dach}); zs = sorted({z for _, z in dach})
        for h in (8, 9): w[idx(xs[0] + 3, 10 - zs[-2], h)] = KAMIN
        w[zelle(xs[-2], 8, zs[len(zs) // 2])] = KLIMA; w[zelle(xs[len(xs) // 2 - 1], 8, zs[1])] = KLIMA
    weg = []
    for n in v['n']:                                              # Nachbarn, soweit sie im Bildgitter liegen
        x0, x1, y0, y1, z0, z1 = n
        for y in range(y0, y1 + 1):
            for z in range(z0, z1 + 1):
                for x in range(x0, x1 + 1):
                    X, D = x + 1, 10 - z
                    if not (1 <= X <= 15 and 1 <= D <= 15): weg.append(1); continue
                    rand = x in (x0, x1) or z in (z0, z1)
                    if y1 - y0 > 2 and y == y1: a = P_DACH
                    elif not rand: raum[idx(X, D, y)] = 1; continue
                    else:
                        a = PUTZ if rnd(x, D, y, 5) & 1 else PUTZ2
                        i = z - z0 if x in (x0, x1) else x - x0; l = z1 - z0 + 1 if x in (x0, x1) else x1 - x0 + 1
                        if y1 - y0 > 2 and 0 < i < l - 1 and (i & 1 or l == 4): a = {1: P_FU, 2: P_FO, 3: P_SIMS}.get(y, a)
                        elif y1 - y0 > 2 and y == 3: a = P_SIMS
                    w[idx(X, D, y)] = a
    if weg: print(f"Level {v['nr']}: {len(weg)} Nachbarzellen liegen ausserhalb des Bildgitters und fehlen")
    for h in range(HH):
        for q in range(16): w[idx(0, q, h)] = w[idx(q, 0, h)] = 255
    return w, raum, sum(map(bool, b))

GEWICHT = (0, 16, 4, 20, 2)
def satz(v):
    """Aufbau des Kopfs ab 0x1400 + 800: siehe welt.h (K_...)"""
    w, raum, n = kleide(v); t = v['werkzeug']; sx, sy, sz = v['start']; m = sum(GEWICHT[b] for b in v['b'])
    nb = sum(PUTZ <= a <= P_SIMS for a in w[:2560])
    return (bytes(w[:2560]) + bytes(r << 4 for r in raum[:2560]) + bytes(v['b']) + bytes([n & 255, n >> 8, v['nr'], 3 if v['ladung3'] else 5,
        t['hammer'], t['kanone'], t['ladung'], t.get('zuendungen', 0), v['feuer'], t['ziel'], t['sparsam'], v['dreh']]) + zelle(sx, sy, sz).to_bytes(2, 'little') + nb.to_bytes(2, 'little') + m.to_bytes(2, 'little') + bytes(2) + v['band']).ljust(SATZ, b'\0')
LEVEL = level.level()
level.tabelle(LEVEL); level.baustellen(LEVEL)
