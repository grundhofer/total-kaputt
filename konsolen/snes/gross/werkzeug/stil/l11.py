"""Level 11 Kirche: heller Kalkputz, Schieferdach, bunte Fenster, Treppengiebel. Dorf am Abend."""
from stil.basis import *
FARBE_A = [(104,74,74), (158,120,104), (212,174,138), (242,214,172), (255,240,206)]
FARBE_B = [(36,38,66), (58,64,100), (90,102,142), (142,156,190)]
FARBE_C = [(86,66,70), (136,106,92), (184,150,116), (226,196,152)]
DUNKEL, HELL = (30,22,42), (255,226,130)
LEUCHTET = 1; MAUER = ST_PUTZ
SCHATTEN = ((.50, .44, .62), (10, 6, 30))
GRUEN = [(38,56,56), (66,94,58), (86,116,60), (132,152,78)]
RUF = [(96,40,46), (150,58,50), (204,90,60), (240,138,90)]
SAND = [(96,72,76), (140,108,96), (188,150,110), (226,190,136), (250,224,170)]
FERN = [(74,62,108), (92,76,120), (116,94,134), (146,120,148), (180,146,160), (50,58,92), (56,68,92), (72,92,92), (102,122,96),
        (84,70,122), (116,86,134), (160,110,144), (206,142,146), (44,38,76), (255,220,120)]
HIMMEL = ((0, (36, 40, 104)), (22, (84, 70, 146)), (40, (186, 100, 138)), (56, (246, 140, 102)), (74, (255, 206, 128)), (208, (255, 214, 150)))
OBEN_WIE = {F_OL: WAND, F_OR: WAND, F_UL: WAND, F_UR: WAND, WAND2: WAND}
ROLLEN = {BETON: (ST_FENSTER, S_MAUER), SIMS: (ST_FENSTER, S_MAUER), F_UL: (ST_PUTZ, S_MAUER), F_UR: (ST_PUTZ, S_MAUER), WAND3: (ST_PUTZ, S_MAUER), WAND2: (ST_LATTE, S_HOLZ), HOLZ: (ST_FARBE_B, S_HOLZ), HOLZ2: (ST_FARBE_B, S_HOLZ), DECK_Z: (ST_PUTZ, S_MAUER)}
GEWICHT = {WAND3: 2}
def zelle(k):
    turm = k.x < 4
    if turm:
        if k.y == 7: return HOLZ2 if k.i in (1, 2) else HOLZ
        if k.y > 4: return (SIMS if k.y == 6 else BETON) if k.i in (1, 2) else WAND
        if k.z == 3 and k.i in (1, 2) and k.y < 2: return WAND2
        return F_UL if k.i == 1 and k.y == 3 and k.seite else F_UR if k.i == 2 and k.y == 3 and k.seite else WAND
    if k.y > 2: return WAND3 if k.x in (5, 9) else DACH
    if k.s == 4: return {2: F_OL, 1: F_OR, 0: F_OR}[k.y]
    return (F_UL if k.z == 4 else F_UR) if k.x == 9 and k.y == 2 and k.z in (4, 5) else WAND
def dach(h):
    h.walm(0, 3, 3, 6, 8); h.walm(1, 2, 4, 5, 9)                # Turmhelm
    h.walm(6, 8, 2, 7, 3, giebel=1); h.walm(6, 8, 3, 6, 4, giebel=1); h.walm(6, 8, 4, 5, 5, giebel=1)
    for x in (5, 9):
        for z in (4, 5): h.setz(x, 5, z, DECK_Z)
def buntglas(u, v, oben):
    if oben and (u - 3.5) ** 2 + (v - 5) ** 2 > 9 and v < 5: return 13 if (u - 3.5) ** 2 + (v - 5) ** 2 < 17 else None
    if u in (0, 7): return 13
    if v % 4 == 3: return 14
    return (15, 9, 4, 15, 9, 3)[(u - 1) // 2 + (v // 4 & 1) * 3]
def tex(a, fl, u, v, drin):
    if a in (DACH, HOLZ, HOLZ2):
        if a == HOLZ2 and fl and 1 < u < 6 and 1 < v < 7: return 14 if v % 2 else 12
        return schiefer(B, u / 8, v / 8, a)
    if not fl: return (5 if (u + v) % 5 else 4) if a in (WAND, WAND3, DECK_Z) else 12
    if a == F_OL: c = buntglas(u, v, 1); return putz(A, u, v, a, 3) if c is None else c
    if a == F_OR: return buntglas(u, v, 0)
    if a in (F_UL, F_UR):                                       # kleines Rundfenster ueber zwei Bloecke
        q = (7 - u if a == F_UL else u) ** 2 + (v - 3.5) ** 2; return 15 if q < 9 else 12 if q < 17 else putz(A, u, v, a, 3)
    if a == WAND2: return 14 if v == 0 or u in (0, 7) else 6 if u % 3 == 0 else 1 + (v in (2, 6))
    if a in (BETON, SIMS):                                      # Schallfenster mit Rundbogen
        if a == SIMS and v < 5 and (u - 3.5) ** 2 + (v - 5) ** 2 > 9: return 13 if (u - 3.5) ** 2 + (v - 5) ** 2 < 17 else putz(A, u, v, a, 3)
        return 13 if u in (0, 7) else 14 if v % 3 else 11
    c = putz(A, u, v, a, 3)
    return 13 if a in (WAND3, DECK_Z) and v == 0 else c
def deckung(p, q, seite, r): return schiefer(B, p, q, 0)
def boden(x, d):
    if x in (2, 3) and 7 < d < 14 or d in (14, 15): return 'pflaster', 0
    if 1 <= x <= 11 and 2 <= d <= 9: return 'platte', 0
    return 'wiese', rnd(x, d, 3) % 3
PAARE = {F_UL: F_UR, F_UR: F_UL}
def fernbild():
    z = {}; huegel(z, 60, 16, 13, 3); huegel(z, 68, 14, 12, 8); huegel(z, 75, 10, 11, 5, wald=1)
    for x, b, h in ((14, 13, 7), (30, 10, 6), (70, 12, 7), (188, 12, 7), (204, 15, 8), (232, 11, 6)):      # das Dorf: kleine Haeuser mit spitzem Dach
        for X in range(x - 1, x + b + 1):
            for Y in range(76 - h - min(X - x + 1, x + b - X), 76 - h): z[X, Y] = 1
        rechteck(z, x, x + b - 1, 76 - h, 82, 5); rechteck(z, x + 3, x + 4, 79 - h, 80 - h, 15); rechteck(z, x + b - 4, x + b - 3, 79 - h, 80 - h, 15)
    return z
SPERRE = 0
def requisit(x, y):                                             # Zypresse
    if 15 <= x <= 16 and y > 28: return 8
    w = 5.2 * min(1, (y + 1) / 13) * (1 if y < 22 else (31 - y) / 9); q = abs(x - 15.5) / max(w, .1)
    if y < 1 or q > 1 or (q > .8 and rnd(x, y) & 1): return 0
    return max(1, min(5, int(3.6 - (x - 15.5) * .32 - y * .03 + (rnd(x, y // 2) - 128) / 160)))
