#!/usr/bin/env python3
"""Baut den Satz eines Levels: Kacheln, Kacheltabelle, Boden, Farben, Himmel, Requisiten, Bauliste mit Zellbildern.
tafeln.py ZIELORDNER NR      schreibt NR_*.bin; unveraenderte Saetze werden uebersprungen (Pruefzahl ueber alle Quellen)

Dreiecksarten: 0 oben links, 1 oben rechts, 2 links A, 3 links B, 4 rechts A, 5 rechts B (A = obere Haelfte). Aufbau der Tabelle: siehe welt.py."""
import hashlib, importlib, os, struct, sys
hier = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, hier); sys.path.insert(0, os.path.join(hier, '..', 'pruefung'))
from arten import *
from welt import rnd, misch, dunkler, heller, idx, PUNKTE, folge, N, HH, OBEN, LINKS, RECHTS
from grund import vor, zurueck, S0, SN, OY, absperrband
import schutt, level
TEILT = {16: 15}                                                 # Szene 16 benutzt Kacheln und Boden von 15, nur Haus, Farben, Himmel und Requisiten sind eigene
SATZ = 0x1800; KACHEL_MAX = 1024; SCHUTTARTEN = {SCHUTT, SCHUTT2, SCHUTT3}
URSPRUNG = ((-8, -8), (0, -8), (-8, -4), (-8, 0), (0, -4), (0, 0))      # linke obere Ecke der Kachel, von der hinteren oberen Ecke des Wuerfels minus 8 aus

# ---------------------------------------------------------------- Farben
def snes(c): return (min(31, int(c[2]) >> 3)) << 10 | (min(31, int(c[1]) >> 3)) << 5 | min(31, int(c[0]) >> 3)
def paletten(st):
    """-> acht Paletten zu 16 Farben (0 bis 255)"""
    li = lambda l: [misch(c, *st.LICHT) for c in l]
    s = [(0, 0, 0)] + li(st.FARBE_A) + li(st.FARBE_B) + li(st.FARBE_C) + li([st.DUNKEL]) + [st.HELL if st.LEUCHTET else li([st.HELL])[0]]
    p = [None] * 8; p[1] = s; p[2] = [misch(c, *st.SCHATTEN) for c in s]
    if st.LEUCHTET: p[2][15] = s[15]
    p[3] = [misch(c, (1.15, .72, .40), (62, 22, 0)) for c in s]
    p[4] = [(0, 0, 0)] + li(st.FERN); p[4][15] = st.FERN[14] if st.LEUCHTET else p[4][15]
    for n, m, z, t in ((5, (.66, .62, .70), (4, 4, 14), st.RAUM_UNTEN), (6, (.72, .62, .60), (8, 2, 6), st.RAUM_OBEN)):
        p[n] = [misch(c, m, z) for c in s]; p[n][10:14] = t[:4]; p[n][15] = t[4]
    p[7] = list(s); p[7][1:6] = li(st.SAND); p[7][6:10] = li(st.GRUEN); p[7][10:14] = li(st.RUF)
    return p
def grau(c): return (c[0] * 30 + c[1] * 59 + c[2] * 11) / 100
def farben(st, P):
    """vier Fassungen zu 512 Byte: hell, Lastansicht, Lastansicht mit hellem Rot, dunkel fuer Menues"""
    cg = [0] * 256; li = lambda l: [misch(c, *st.LICHT) for c in l]
    for p in range(1, 8):
        for i in range(1, 16): cg[p * 16 + i] = snes(P[p][i])
    # BG3: Staub in Sonne, Schatten, Feuerschein; Anzeige
    staub = lambda l: [tuple(min(255, v * st.STAUB * t) for v, t in zip(c, st.STAUBTON)) for c in l]
    for p, f in enumerate((staub(((168,134,120), (212,180,150), (248,222,184))), staub(((146,115,112), (188,156,138), (224,194,164))), ((30,24,40), (240,150,40), (255,222,96)), ((30,24,40), (180,180,190), (255,255,255)))):
        for i, c in enumerate(f): cg[p * 4 + 1 + i] = snes(c)
    # Sprites des grossen Stuecks: 15 Farben fuer drei Verlaeufe in Sonne und Schatten. Die Plaetze stehen in stempel.py (SP)
    s, d = P[1], P[2]; mitte = lambda a, b: tuple((p + q) / 2 for p, q in zip(a, b))
    sp = [None, d[2], s[2], s[3], s[4], s[9], mitte(s[6], s[7]), s[8], d[7], mitte(d[12], d[13]), mitte(d[3], d[4]), s[11], s[12], s[13], s[14], s[15]]
    for p, f in ((1, sp), (4, sp), (5, [None] + li(st.BAUM)), (6, [None] + li(st.BAUM)), (0, UI), (2, UI), (3, GLUT), (7, LOGO)):
        for i in range(1, 16): cg[128 + p * 16 + i] = snes(f[i])
    aus = [cg]
    def tief(c): g = grau(c); return tuple(v * f for v, f in zip((g * .6 + c[0] * .4, g * .6 + c[1] * .4, g * .6 + c[2] * .4), (.40, .44, .62)))
    hoch = max(grau(P[1][i]) for i in range(1, 14))
    for fassung in (0, 1):                                      # Umgebung dunkel, drei Klassen in den Paletten 5 gruen, 6 gelb, 3 rot
        la = list(cg)
        for p in range(1, 8):
            for i in range(1, 16):
                if p in (3, 5, 6):
                    f = {5: (.34, .92, .46), 6: (1.12, .86, .20), 3: (1.5, .9, .7) if fassung else (1.18, .22, .16)}[p]; g = 46 + min(1, grau(P[1][i]) / hoch) * 200 if i != 14 else 24
                    la[p * 16 + i] = snes([min(255, g * v) for v in f])
                else: la[p * 16 + i] = snes(tief(P[p][i]))
        for p, f in ((1, sp), (4, sp), (5, [None] + li(st.BAUM)), (6, [None] + li(st.BAUM))):      # Splitter, fallendes Stueck und Requisiten: dunkel wie alles, was keine Last zeigt
            for i in range(1, 16): la[128 + p * 16 + i] = snes(tief(f[i]))
        aus.append(la)
    du = list(cg); m = (.36, .36, .46), (0, 0, 6)
    for p in range(1, 8):
        for i in range(1, 16): du[p * 16 + i] = snes(misch(P[p][i], *m))
    for p, f in ((1, sp), (4, sp), (5, [None] + li(st.BAUM)), (6, [None] + li(st.BAUM))):
        for i in range(1, 16): du[128 + p * 16 + i] = snes(misch(f[i], *m))
    for i in (1, 2, 3, 5, 6, 7): du[i] = sum(int((du[i] >> 5 * k & 31) * f) << 5 * k for k, f in enumerate((.4, .4, .5)))      # auch der Staub
    return aus + [du]
UI = [(0,0,0), (24,16,32), (255,255,255), (255,232,120), (255,168,48), (232,84,32), (150,36,36), (90,90,104), (150,150,164), (210,210,216), (120,70,36), (176,112,56), (60,60,76), (255,250,200), (40,120,220), (120,190,250)]
GLUT = [(0,0,0), (40,16,24), (255,255,236), (255,226,92), (255,158,36), (236,84,24), (150,36,28), (64,214,104), (22,104,60), (255,200,40), (150,104,10), (240,56,40), (120,20,24), (255,250,200), (90,90,104), (190,190,200)]
LOGO = [(0,0,0), (26,18,34), (104,40,34), (150,60,42), (196,86,54), (232,126,74), (255,182,116), (92,86,100), (150,144,150), (214,206,196), (255,250,230), (70,28,30), (255,214,120), (120,48,38), (60,54,70), (180,72,46)]
def himmel(st):
    """zwei HDMA-Tafeln: hell und fuer Menues dunkel. Zeilen abwechseln = Zwischenstufen"""
    def farbe(y):
        for (y0, a), (y1, b) in zip(st.HIMMEL, st.HIMMEL[1:]):
            if y <= y1: f = (y - y0) / (y1 - y0); c = [p * (1 - f) + q * f for p, q in zip(a, b)]; break
        return [min(31, int(v / 8 + (.75 if y & 1 else .25))) for v in c]
    pack = lambda c: struct.pack('<H', sum(int(v) << 5 * i for i, v in enumerate(c)))
    return b''.join(b''.join(bytes([1, 0, 0]) + pack([v * f for v, f in zip(farbe(y), m)]) for y in range(208)) + bytes([1, 0, 0, 0, 0, 0]) for m in ((1, 1, 1), (.36, .36, .5)))

# ---------------------------------------------------------------- Zellbilder
BLOCK_RISS = {WAND: 2, WAND2: 2, WAND3: 2, HOLZ: 6, HOLZ2: 6, BETON: 11, SIMS: 11, DACH: 6, PUTZ: 2, PUTZ2: 2, DECK_Z: 10}      # Farbe der Ausbrueche
def kanon(st, a, riss, art, f1, f2, drin, sonne):
    """Ersatzregel: fasst zusammen, was man kaum unterscheidet. -> Schluessel fuer kachel()"""
    seite = art > 1; glut = drin == 3
    if glut: drin = 0; sonne = 1
    if a in SCHUTTARTEN: return a, riss, art, 0, 0, 3 if glut else 0, 1 if glut else sonne
    if a in KEILE: return WALM_K, min(riss, 2), art, 0, int(f2 or a not in (WALM_K, WALM_Z)) if not seite else 0, 3 if glut else 0, 1
    if drin and seite and a in st.INNENWAND: a = INNEN
    elif drin: sonne = 0
    if not seite: a = st.OBEN_WIE.get(a, a)
    if a in (WAND3, HOLZ2, PUTZ2) and riss: a -= 1 if a != WAND3 else 2
    if a == HOLZ2 and riss > 1: a = HOLZ
    if a in (F_OL, F_OR, F_UL, F_UR, P_FO, P_FU, DECK_Z) and riss == 3: riss = 2
    if riss >= 2 and not (seite and art & 1): f1 = 0
    if riss and seite and not art & 1: f1 = 0
    if a in NACHBAR and a not in (PUTZ, PUTZ2) and riss: f1 = f2 = 0
    return a, riss, art, f1, f2, 3 if glut else drin, sonne
def dachpunkt(p, art, rechts):
    """Punkt der Kachel -> (Lage an der Traufe, Weg die Schraege hinunter), je 0 bis 1 im Block; die Flaeche laeuft ueber die Zellgrenzen weiter"""
    x = URSPRUNG[art][0] + (p & 7) + .5; y = URSPRUNG[art][1] + (p >> 3) + .5
    if rechts: x = -x
    q = (y + 8 - x / 2) / 16; return (q + x / 8) % 1, q % 1
def kachel(st, a, riss, art, f1, f2, drin, sonne):
    fl = OBEN if art < 2 else LINKS if art < 4 else RECHTS; t = [0] * 64
    if a in SCHUTTARTEN:
        for p, u, v in PUNKTE[art]:
            c = schutt.BILDER[riss * 3 + a - SCHUTT][(p >> 3) + (0, 0, 4, 8, 4, 8)[art]][(p & 7) + (0, 8, 0, 0, 8, 8)[art]]
            t[p] = dunkler(c) if art in (3, 5) and p >> 3 > 3 else c
        return bytes(t)
    if a == WALM_K:                                             # Dachschraege: vorn oder rechts
        rechts = art > 3 or (art == 0 and not f2) or (art == 1 and f2)
        for p, u, v in PUNKTE[art]:
            a_, q = dachpunkt(p, art, rechts); c = st.deckung(a_, q, rechts, riss)
            if rechts and not st.DACH_HELL: c = dunkler(c)
            s = rnd(int(a_ * 4), int(q * 4), riss, art > 1)
            if riss and s < (0, 34, 96)[riss]: c = 14 if riss > 1 and s < 50 else dunkler(dunkler(c))
            t[p] = c
        return bytes(t)
    for p, u, v in PUNKTE[art]:
        halb = art & 1; r = rnd(u, v, a)
        if a == INNEN:
            c = st.tapete(u, v, drin)
            if fl == RECHTS: c = dunkler(c)
            if sonne: c = heller(c)
        elif a in NACHBAR: c = st.nachbar(a, fl, u, v); c = 14 if riss and a in (P_FO, P_FU) and 1 < u < 6 and fl else c
        else: c = st.tex(a, min(fl, 1), u, v, drin)
        if a in (F_OL, F_OR, F_UL, F_UR) and fl:
            if riss and c in st.GLAS: c = (15 if (u * 3 + v * 5) % 7 == 0 else c) if riss == 1 else 14 if (u + v * 2) % 9 else 13
        # Kanten
        elif fl == OBEN:
            if f1 and (v if halb else u) < 2: c = dunkler(dunkler(c)) if (v if halb else u) == 0 else dunkler(c)
            if f2 and (u if halb else v) == 7: c = heller(c) if riss < 2 else 14
            if riss and f2 and (u if halb else v) == 6 and r & 1: c = dunkler(c)
        if fl:
            if halb == 0:
                if f1 and v == 0: c = heller(c)
                if f2 and riss and u <= (1, 2, 0, 1, 2, 1, 0, 2)[v]: c = (3, 11, 2, 11)[v & 3]
            else:
                if f1 and v >= 6: c = dunkler(dunkler(c)) if v == 7 else dunkler(c)
                if f2 and riss and u >= 7 - (1, 0, 2, 1, 0, 2, 1, 1)[v]: c = (2, 10, 3, 14)[v & 3]
                elif f2 and u == 7: c = heller(c)
        if riss and a not in (F_OL, F_OR, F_UL, F_UR, P_FO, P_FU):
            weg = (3, 4, 4, 5, 4, 3, 2, 3); quer = (5, 5, 4, 4, 3, 2, 2, 1)
            if u == weg[(v + a) & 7] and (riss > 1 or v < 6): c = dunkler(dunkler(c)) if riss < 3 else 14
            elif riss >= 2 and v == quer[(u + a * 3) & 7] and u > 2: c = dunkler(dunkler(c))
            elif riss >= 2 and u == weg[(v + a) & 7] + 1 and fl: c = heller(c)
            elif riss == 3 and rnd(a, fl, u // 3, v // 3, 9) < 90: c = BLOCK_RISS.get(a, 2); c = dunkler(c) if v % 3 == 2 else c
        if a in NACHBAR and not drin and not (sonne and fl != RECHTS): c = dunkler(c)
        t[p] = c
    return bytes(t)

# ---------------------------------------------------------------- Boden, Ferne, Absperrband
def boden_sicht(st, v, X, D, sand=()):
    x, d = zurueck(v, X, D)
    for x0, x1, z0, z1 in sand:                                 # Sandbett in Kernzellen
        if x0 <= x - 1 <= x1 and z0 <= 10 - d <= z1:
            rand = 0
            for i, (dx, dd) in enumerate(((-1, 0), (0, -1), (1, 0), (0, 1))):
                if not any(p0 <= x + dx - 1 <= p1 and q0 <= 10 - d - dd <= q1 for p0, p1, q0, q1 in sand): a, c = vor(v, x + dx, d + dd); rand |= 1 << [(-1, 0), (0, -1), (1, 0), (0, 1)].index((a - X, c - D))
            return 'sand', rand
    b, var = st.boden(x, d)
    if b in st.RICHTUNG: a, c = vor(v, x + var[0], d + var[1]); var = (a - X, c - D)
    return b, var
def fern_welt(st):
    alle = []
    for x0, d0, b, t, h, stil in st.HAEUSER:
        z = {}; alle.append(z)
        for x in range(b):
            for d in range(t):
                for i in range(h): z[x0 + x, d0 + d, i] = ('dach', stil) if i == h - 1 else ('wand', stil + ((x if d == t - 1 else d) & 1) * 2 + (i & 1) * 4)
    return alle
def grund(st, v, sand, band, sky):
    """-> {(c,s): (kachel_hell, pal, kachel_dunkel, pal)} fuer Blick v"""
    z = {}; fuss = {}; frei = lambda X, D: boden_sicht(st, v, X, D)[0] not in ('asphalt', 'strich', 'rinne', 'gleis')
    for teile in fern_welt(st):                                 # ferne Haeuser stehen im Bild fest; was dort auf einer Strasse stuende, entfaellt
        if v and not all(frei(x, d) for x, d, h in teile): continue
        z.update(teile); fuss.update({(x, d): was[1] for (x, d, h), was in teile.items() if was[0] == 'wand'})
    def haus(was, art): k = [0] * 64; fl = OBEN if art < 2 else LINKS if art < 4 else RECHTS; [k.__setitem__(p, st.fern_haus(was, art, u, w, fl)) for p, u, w in PUNKTE[art]]; return bytes(k), 4, bytes(k), 4
    def sockel(c, s):                                           # Haeuser reichen weiter hinunter, sonst schweben sie vor der Ferne
        L = (c + s) % 2 != 0; k = c + 1 if L else c; x0 = (s + 2 + k) // 2; d0 = (s + 2 - k) // 2
        for h in range(-1, -14, -1):
            for x, d, art in (((x0+h-1, d0+h, 4), (x0+h-1, d0+h-1, 3)) if L else ((x0+h, d0+h-1, 2), (x0+h-1, d0+h-1, 5))):
                if (x, d) in fuss: return haus(('wand', fuss[x, d] & 3 | (h & 1) * 4), art)
        return None
    aus = {}
    for s in range(S0, S0 + SN):
        for c in range(-16, 16):
            t = None
            for x, d, h, art in folge(c, s):
                if 1 <= x < N and 1 <= d < N and h >= 0: continue
                if h >= 0:
                    if (x, d, h) in z: t = haus(z[x, d, h], art); break
                else:
                    dr = 1 if (c + s) % 2 == 0 else 0; vorn = 1 <= x < N and 1 <= d < N
                    if s < st.GRENZE + (rnd(c // 2, 9) & 1) * 2 * st.DUNST and not vorn: t = sockel(c, s); break
                    b, var = boden_sicht(st, v, x, d, sand); k = [0] * 64; e = [0] * 64
                    da = [p for p, _, _ in PUNKTE[dr] if (128 + 8 * c + p % 8, OY + 4 * s + p // 8) in band]
                    fern = st.DUNST and s < 10 and (x < 1 or d < 1) and b != 'sand'
                    if da: x, d = 1, 1; var = 0 if b in ('wiese', 'sand') else var       # unter dem Band ein ruhiger Boden: sonst braeuchte jedes Feld eine eigene Kachel
                    for p, u, w in PUNKTE[dr]:
                        f, pal = st.bodenbild(b, var, u, w, x, d)
                        if fern: f, pal = {10: 1, 11: 2, 12: 3, 13: 4}.get(f, f) if pal == 1 else (9 if f > 7 else 8), 4
                        k[p] = f; e[p] = max(1, f - 2) if b == 'sand' else dunkler(f) if pal == 7 else f
                    for p in da: k[p] = e[p] = (st.BAND_ROT[pal], 15 if pal != 4 else 13, 14)[band[128 + 8 * c + p % 8, OY + 4 * s + p // 8]]
                    t = (bytes(k), pal, bytes(e), 2 if pal == 1 else pal)
            if t is None:
                k = [0] * 64
                for p, u, w in PUNKTE[1 if (c + s) % 2 == 0 else 0]: k[p] = sky.get((128 + 8 * c + p % 8, OY + 4 * s + p // 8), 0)
                t = (bytes(k), 4, bytes(k), 4)
            aus[c, s] = t
    return aus

# ---------------------------------------------------------------- Haus einkleiden
class Kleid:
    """Ein Block fuer den Stil: x, y, z, Stoff s (1 Mauer, 2 Holz, 3 Beton, 4 Glas); seite (dx, dz) der Aussenwand oder None, i von l entlang der Wand
    (von links gesehen), u von unten und g Hoehe der Wand aus gleichem Stoff; oben: nichts darueber; hoch: oberste Lage des Hauses"""
class Haus:
    def __init__(h, v):
        h.nr = v['nr']; h.b = v['b']; h.w = [0] * 4096; h.raum = [0] * 4096; h.hoch = max(y for y in range(8) for z in range(10) for x in range(10) if h.da(x, y, z)); h.luft = h.aussen()
    def da(h, x, y, z): return h.b[x + 10 * (z + 10 * y)] if 0 <= x < 10 and 0 <= y < 8 and 0 <= z < 10 else 0
    def aussen(h):
        offen = [(-1, 0, -1)]; weg = set(offen)
        while offen:
            x, y, z = offen.pop()
            for n in ((x+1,y,z), (x-1,y,z), (x,y+1,z), (x,y-1,z), (x,y,z+1), (x,y,z-1)):
                if n in weg or not (-1 <= n[0] <= 10 and 0 <= n[1] <= 8 and -1 <= n[2] <= 10) or h.da(*n): continue
                weg.add(n); offen.append(n)
        return weg
    def setz(h, x, y, z, a): h.w[idx(x + 1, 10 - z, y)] = a
    def art(h, x, y, z): return h.w[idx(x + 1, 10 - z, y)]
    def walm(h, x0, x1, z0, z1, y, fuellen=1, giebel=0):
        """Ring aus Dachschraegen um das Rechteck; innen Fuellung, damit nichts schwebt. Bloecke des Kerns bekommen die Kernart.
        giebel: nur vorn und hinten schraeg, an den Enden steht eine Giebelwand"""
        for z in range(z0, z1 + 1):
            for x in range(x0, x1 + 1):
                v, r, hi, li = z == z0, x == x1, z == z1 and z1 > z0, x == x0 and x1 > x0; k = h.da(x, y, z)
                if giebel: r = li = 0
                if v or r or hi or li:
                    l = (1 if r else 7 if li else 0) if v else (3 if r else 5 if li else 4) if hi else 2 if r else 6
                    h.setz(x, y, z, (KERN_KEIL if k else ZUB_KEIL)[l]); h.raum[idx(x + 1, 10 - z, y)] |= l + 1
                elif fuellen and not k: h.setz(x, y, z, DECK_Z)
    def kante(h, x0, x1, z0, z1, y, a=DECK_Z):
        for z in range(z0, z1 + 1):
            for x in range(x0, x1 + 1):
                if x in (x0, x1) or z in (z0, z1): h.setz(x, y, z, a)
def innen(k, x, y, z): return k[0] <= x <= k[1] and k[2] <= y <= k[3] and k[4] <= z <= k[5]
def kleide(st, v):
    h = Haus(v)
    for y in range(8):
        for z in range(10):
            for x in range(10):
                s = h.da(x, y, z)
                if not s:
                    if (x, y, z) not in h.luft: h.raum[idx(x + 1, 10 - z, y)] = (1 + (y > 3)) << 4
                    continue
                k = Kleid(); k.x, k.y, k.z, k.s, k.da, k.hoch, k.nr = x, y, z, s, h.da, h.hoch, v['nr']; k.ding = next((d[4] for d in v.get('dinge', ()) if innen(d[1], x, y, z)), ''); k.seite = None; k.i = k.l = 0; k.oben = not h.da(x, y + 1, z)
                k.u = 0; k.g = 1
                while y > k.u and h.da(x, y - k.u - 1, z) in (s, 4 if s != 3 else s): k.u += 1
                while h.da(x, y - k.u + k.g, z) in (s, 4 if s != 3 else s): k.g += 1
                for dx, dz, ux, uz in ((0, -1, 1, 0), (1, 0, 0, 1), (0, 1, 1, 0), (-1, 0, 0, 1)):
                    if (x + dx, y, z + dz) not in h.luft: continue
                    i = 0
                    while h.da(x - ux * (i + 1), y, z - uz * (i + 1)): i += 1
                    j = i + 1
                    while h.da(x + ux * (j - i), y, z + uz * (j - i)): j += 1
                    k.seite, k.i, k.l = (dx, dz), j - 1 - i if dz > 0 or dx < 0 else i, j; break      # hinten und links sieht man die Wand andersherum
                h.setz(x, y, z, st.zelle(k))
    st.dach(h); weg = 0
    for x0, x1, y0, y1, z0, z1 in v['n']:                       # Nachbarn, soweit sie im Bildgitter liegen
        for y in range(y0, y1 + 1):
            for z in range(z0, z1 + 1):
                for x in range(x0, x1 + 1):
                    X, D = x + 1, 10 - z
                    if not (1 <= X <= 15 and 1 <= D <= 15): weg += 1; continue
                    n = next((d for d in v.get('dinge', ()) if innen(d[1], x, y, z)), None)
                    if n: q = n[1]; a = st.ding_art(n[4], x - q[0], y - q[2], z - q[4], q[1] - q[0] + 1, q[3] - q[2] + 1, q[5] - q[4] + 1)
                    elif y1 - y0 > 1 and y == y1 or y1 == y0: a = P_DACH
                    elif not (x in (x0, x1) or z in (z0, z1)): h.raum[idx(X, D, y)] = 1 << 4; continue
                    else:
                        a = PUTZ if rnd(x, D, y, 5) & 1 else PUTZ2; i = z - z0 if x in (x0, x1) else x - x0; l = z1 - z0 + 1 if x in (x0, x1) else x1 - x0 + 1
                        if y1 - y0 > 2 and 0 < i < l - 1 and (i & 1 or l == 4): a = {1: P_FU, 2: P_FO, 3: P_SIMS}.get(y, a)
                        elif y1 - y0 > 2 and y == 3: a = P_SIMS
                    h.w[idx(X, D, y)] = a
    if weg: print(f"Level {v['nr']}: {weg} Nachbarzellen liegen ausserhalb des Bildgitters und fehlen")
    for y in range(HH):
        for q in range(16): h.w[idx(0, q, y)] = h.w[idx(q, 0, y)] = 255
    return h.w, h.raum
def rollen(st):
    """32 Byte fuer das Spiel: Blockbild | Schuttbild << 4 | Gewicht << 6"""
    bild = {WAND: st.MAUER, WAND2: st.MAUER, WAND3: st.MAUER, F_OL: ST_FENSTER, F_OR: ST_FENSTER, F_UL: ST_FENSTER, F_UR: ST_FENSTER, BETON: ST_STEIN, SIMS: ST_STEIN, HOLZ: ST_BRETT, HOLZ2: ST_BRETT, DACH: ST_FARBE_B, DECK_Z: ST_FARBE_B, WALM_K: ST_KEIL, WALM_Z: ST_KEIL}
    sch = {BETON: S_STEIN, SIMS: S_STEIN, F_OL: S_STEIN, F_OR: S_STEIN, F_UL: S_STEIN, F_UR: S_STEIN, HOLZ: S_HOLZ, HOLZ2: S_HOLZ, DACH: S_HOLZ}
    gew = {BETON: 1, SIMS: 1, HOLZ: 2, HOLZ2: 2, DACH: 2}
    for a in KEILE: bild[a], sch[a], gew[a] = ST_KEIL, S_HOLZ, 2
    for a, (b, s) in st.ROLLEN.items(): bild[a], sch[a] = b, s
    gew.update(st.GEWICHT); return bytes(bild.get(a, 0) | sch.get(a, 0) << 4 | gew.get(a, 0) << 6 for a in range(32))
STOFFMASSE = (0, 16, 4, 20, 2)
def satz(st, v):
    """Kopf ab 0x1400 + 800: siehe welt.h (K_...). Raum: Bit 4, 5 Innenraum, Bit 0 bis 3 Lage der Dachschraege + 1"""
    w, raum = kleide(st, v); t = v['werkzeug']; sx, sy, sz = v['start']; m = sum(STOFFMASSE[b] for b in v['b']); n = sum(map(bool, v['b']))
    nb = sum(PUTZ <= a <= P_SIMS for a in w[:2560])
    return (bytes(w[:2560]) + bytes(raum[:2560]) + bytes(v['b']) + bytes([n & 255, n >> 8, v['nr'], 3 if v['ladung3'] else 5,
        t['hammer'], t['kanone'], t['ladung'], t.get('zuendungen', 0), v['feuer'], t['ziel'], t['sparsam'], v['dreh']]) + idx(sx + 1, 10 - sz, sy).to_bytes(2, 'little') + nb.to_bytes(2, 'little') + m.to_bytes(2, 'little') + bytes(2) + v['band'] + rollen(st) + level.zusatzkopf(v)).ljust(SATZ + 512 * ('dinge' in v), b'\0')

# ---------------------------------------------------------------- Alles zusammen
def bitebenen(t, n):
    a = bytearray(8 * n)
    for y in range(8):
        for x in range(8):
            for e in range(n):
                if t[y * 8 + x] >> e & 1: a[(e >> 1) * 16 + y * 2 + (e & 1)] |= 128 >> x
    return bytes(a)
FH = [(p & 56) | (7 - (p & 7)) for p in range(64)]; FV = [(56 - (p & 56)) | (p & 7) for p in range(64)]; CACHE = {}
def norm(k):
    if k not in CACHE: a = bytes(k[i] for i in FH); b = bytes(k[i] for i in FV); c = bytes(a[i] for i in FV); CACHE[k] = min((k, 0), (a, 0x4000), (b, 0x8000), (c, 0xc000))
    return CACHE[k]
def worte(l): return struct.pack(f'<{len(l)}H', *[v & 65535 for v in l])
def level_daten():
    import level
    l = level.level(); level.tabelle(l); level.baustellen(l); return l
def VERBUND(nr): return [n for n in range(1, 17) if TEILT.get(n, n) == TEILT.get(nr, nr)]
def quellen(nr):
    d = [os.path.join(hier, n) for n in ('tafeln.py', 'arten.py', 'welt.py', 'grund.py', 'schutt.py', 'stil/basis.py', *(f'stil/l{n:02d}.py' for n in VERBUND(nr)))] + [os.path.join(hier, '..', n) for n in ('pruefung/level.py', 'level/LISTEN.md', 'level/ZUSATZ.md', 'level/level_snes.c', 'level/level.c')]
    return hashlib.sha256(b''.join(open(f, 'rb').read() if os.path.exists(f) else b'' for f in d)).hexdigest()
ALLE = ('tabelle', 'kacheln', 'grund', 'satz', 'farben', 'himmel', 'requisiten', 'baum'); NUR = ALLE[3:]
def baue(ziel, nr, v, still=0, dazu=()):
    """dazu: Szenen, die sich die Kacheln dieser Szene leihen (TEILT)"""
    pz = quellen(nr); leiht = nr in TEILT; TEILE = NUR if leiht else ALLE; mark = os.path.join(ziel, f'{nr:02d}_pruefzahl.txt'); n_ = lambda t: os.path.join(ziel, f'{nr:02d}_{t}.bin')
    if os.path.exists(mark) and open(mark).read() == pz and all(os.path.exists(n_(t)) for t in TEILE): return
    st = importlib.import_module(f'stil.l{nr:02d}' if os.path.exists(os.path.join(hier, f'stil/l{nr:02d}.py')) else 'stil.basis'); P = paletten(st); gewicht = {}
    def nimm(k, g): n, f = norm(k); gewicht[n] = gewicht.get(n, 0) + g; return n, f
    da = {a & 31 for q in ((v,) if leiht else (v, *dazu)) for a in kleide(st, q)[0][:2560] if a not in (0, 255)} | ({WAND2} if v['werkzeug'].get('stuetzen') else set())      # nur was in diesem Haus vorkommt, braucht gute Kacheln
    if da & KEILE: da |= KEILE | {DACH}
    eintraege = [None] * 32768; kk = {}; fassungen = (0,) if 'dinge' in v else (0, 1)      # Schadenskarten haben kein Absperrband
    for i in range(0 if leiht else 32768):
        z = i & 127; a = z & 31; r = z >> 5; art = i >> 7 & 7
        if not 0 < a < 31 or art > 5 or (a not in da and a not in SCHUTTARTEN) or art in LEER.get(a, ()): continue
        if art > 3: a = st.PAARE.get(a, a)                      # auf der rechten Seite laeuft u von rechts nach links: linke und rechte Haelfte tauschen
        key = kanon(st, a, r, art, i >> 10 & 1, i >> 11 & 1, i >> 12 & 3, i >> 14)
        if key not in kk: kk[key] = nimm(kachel(st, *key), 4 if a in SCHUTTARTEN else {0: 3, 1: 1.2, 2: 1, 3: 1}[r])
        dr, so = i >> 12 & 3, i >> 14                           # Palette aus der echten Lage, nicht aus der Ersatzregel
        if (a in SCHUTTARTEN or a in KEILE) and dr in (1, 2): dr = 0
        if a in KEILE: so = not st.DACH_HELL or not (art > 3 or (art == 0 and not i >> 11 & 1) or (art == 1 and i >> 11 & 1))
        elif art > 3 and not dr: so = 0
        eintraege[i] = (kk[key], 3 if dr == 3 else 4 + dr if dr else 7 if a in NACHBAR else 1 if so else 2)
    sky = st.fernbild(); boeden = {}; ohne = {q: grund(st, q, (), (), sky) for q in range(0 if leiht else 4)}; ohne_da = {}; import level
    for g in () if leiht else fassungen:
        for q in range(4):
            gr = [None] * (SN * 64); boeden[g, q] = gr; band = absperrband(q, lambda x, d: level.innen(v['band'], x, d), g)
            for (c, s), (k0, p0, k1, p1) in grund(st, q, v['sandbett'], band, sky).items():
                n = (s - S0) * 32 + c + 16; alt = ohne[q][c, s] == (k0, p0, k1, p1); wt = (9 if not q else 4) * (1 if not g else .5) * 2      # Blick 0 ist der haeufigste
                if alt and (q, n) in ohne_da: gr[n], gr[n + SN * 32] = ohne_da[q, n]; continue
                gr[n] = (nimm(k0, wt), p0); gr[n + SN * 32] = (nimm(k1, wt), p1)
                if alt: ohne_da[q, n] = gr[n], gr[n + SN * 32]
    vorher = len(gewicht); leer = bytes(64); gewicht.setdefault(leer, 1e9)
    # Aehnliche zusammenlegen: Farbabstand in Palette 1, nur bei gleichem Umriss
    S = P[1]; ab = [[sum((p - q) ** 2 for p, q in zip(S[i], S[j])) ** .5 if i and j else 9999 for j in range(16)] for i in range(16)]; gruppen = {}
    for k in gewicht: gruppen.setdefault(bytes(x > 0 for x in k), []).append(k)
    paare = []
    for gl in gruppen.values():
        ma = [i for i in range(64) if gl[0][i]]; kurz = [[k[i] for i in ma] for k in gl]
        for i, p in enumerate(gl):
            a = [ab[x] for x in kurz[i]]
            for j in range(i):
                d = 0
                for x, y in zip(a, kurz[j]):
                    d += x[y]
                    if d > 1100: break
                else: paare.append((d * min(gewicht[p], gewicht[gl[j]]) ** .5, p, gl[j]))
    paare.sort(key=lambda t: t[0]); ersatz = {}; ziele = set(); zahl = len(gewicht); schlimm = 0
    for d, p, q in paare:
        if zahl <= KACHEL_MAX: break
        if p in ersatz or q in ersatz: continue
        if gewicht[p] > gewicht[q]: p, q = q, p
        if p in ziele: continue
        ersatz[p] = q; ziele.add(q); zahl -= 1; schlimm = d
    if zahl > KACHEL_MAX: sys.exit(f'FEHLER: Level {nr}: {zahl} Kacheln, Platz fuer {KACHEL_MAX}')
    nummer = {leer: 0}
    for k in gewicht:
        if k not in ersatz: nummer.setdefault(k, len(nummer))
    def eintrag(e):
        if e is None: return 0
        (k, f), p = e; return nummer[ersatz.get(k, k)] | p << 10 | f
    aus = {'kacheln': b''.join(bitebenen(k, 4) for k in nummer).ljust(32768, b'\0'), 'tabelle': worte([eintrag(e) for e in eintraege]),
        'grund': b''.join(worte([eintrag(e) for e in boeden[g, q]]) for g in fassungen for q in range(4)) if not leiht else b'', 'satz': satz(st, v), 'farben': b''.join(worte(f) for f in farben(st, P)), 'himmel': himmel(st),
        'requisiten': bytes(x for q in range(4) for r in requisiten(st, q, v) for x in r),
        'baum': b''.join(bitebenen([st.requisit(tx * 8 + x, ty * 8 + y) & 15 for y in range(8) for x in range(8)], 4) for ty in range(4) for tx in range(4))}
    for t in TEILE: open(n_(t), 'wb').write(aus[t])
    open(mark, 'w').write(pz)
    if not still: print(f'Level {nr:2d}: {vorher} verschiedene Kacheln, {len(ersatz)} zusammengelegt, {len(nummer)} belegt; groesster Fehler {schlimm:.0f}', flush=True)
def verdeckt(lv, v, X, Y, x, d):
    """steht ein Haus vor dem Requisit? Sprites liegen immer vorn, es klebte sonst an der Wand"""
    saeule = {}
    for x0, x1, y0, y1, z0, z1 in lv['n']:
        for q in range(x0, x1 + 1):
            for z in range(z0, z1 + 1): saeule[q, z] = max(saeule.get((q, z), 0), y1 + 2)
    for i, b in enumerate(lv['b']):
        if b: k = i % 10, i // 10 % 10; saeule[k] = max(saeule.get(k, 0), i // 100 + 1)
    for (q, z), h in saeule.items():
        a, b = vor(v, q + 1, 10 - z); mx, my = 128 + 8 * (a - b), 72 + 4 * (a + b)
        if a + b > x + d and mx - 8 < X + 28 and mx + 8 > X + 4 and my - 8 * h - 4 < Y + 30 and my + 8 > Y + 4: return 1
    return 0
def requisiten(st, v, lv):
    """je Blick fuenf Plaetze: Bild-x, Bild-y, Bild (0 Requisit, 1 Absperrung)"""
    o = []
    for X, Y in st.REQ_ORTE:
        if len(o) == st.REQ_ZAHL: break
        a, b = (X + 16 - 128) // 8, (Y + 30 - 72) // 4; x, d = (a + b) // 2, (b - a) // 2
        if boden_sicht(st, v, x, d)[0] in st.REQ_BODEN and not (1 <= x <= 15 and 1 <= d <= 15) and all(abs(X - p) + abs(Y - q) > 40 for p, q, _ in o) and not verdeckt(lv, v, X, Y, x, d): o.append((X, Y, 0))
    if not v and st.SPERRE: o.append((98, 160, 1))
    return (o + [(0, 224, 0)] * 5)[:5]
def alle(ziel, nummern=None):
    """alle Saetze, hoechstens BL_KERNE (4) zugleich"""
    from multiprocessing import Pool
    os.makedirs(ziel, exist_ok=True); l = level_daten(); a = [(ziel, v['nr'], v, 0, [q for q in l if TEILT.get(q['nr']) == v['nr']]) for v in l if not nummern or v['nr'] in nummern]
    with Pool(int(os.environ.get('BL_KERNE', 4))) as p: p.starmap(baue, a, 1)
    return [v['nr'] for v in l]
if __name__ == '__main__': alle(sys.argv[1], [int(n) for n in sys.argv[2:]])
