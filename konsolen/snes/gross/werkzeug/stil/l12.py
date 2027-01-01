"""Level 12 Silo: silbernes Wellblech, orangerotes Band und Spitzdaecher, Betonbeine. Hafen an einem grauen Tag."""
from stil.basis import *
FARBE_A = [(88,100,116), (130,144,160), (174,188,200), (212,224,230), (244,250,250)]
FARBE_B = [(124,42,28), (180,66,34), (230,104,48), (255,168,96)]
FARBE_C = [(88,86,88), (126,124,122), (166,162,156), (206,202,192)]
DUNKEL, HELL = (30,32,44), (255,250,232)
SCHATTEN = ((.60, .62, .72), (2, 4, 14)); MAUER = ST_LATTE
SAND = [(100,88,64), (138,122,82), (174,156,106), (204,188,138), (232,220,178)]
GRUEN = [(40,64,76), (58,86,98), (90,120,130), (164,186,188)]        # Hafenwasser
RUF = [(50,54,68), (74,80,94), (104,110,122), (148,154,160)]
FERN = [(118,128,138), (136,146,154), (156,164,170), (180,186,188), (104,114,126), (52,78,90), (76,102,112), (108,132,138), (176,192,192),
        (124,134,142), (150,84,70), (70,104,136), (152,160,168), (62,70,84), (240,240,226)]
HIMMEL = ((0, (112, 126, 146)), (30, (144, 156, 170)), (56, (180, 188, 194)), (74, (210, 212, 208)), (208, (210, 212, 208)))
STAUBTON = (1, .97, .88)                                         # Kornstaub
BAND_ROT = {1: 8, 7: 3, 4: 5}
ROLLEN = {WAND3: (ST_STEIN, S_STEIN), HOLZ: (ST_LATTE, S_MAUER), HOLZ2: (ST_BRETT, S_HOLZ), WAND: (ST_FARBE_B, S_HOLZ), SIMS: (ST_STEIN, S_STEIN), WAND2: (ST_LATTE, S_MAUER)}
GEWICHT = {SIMS: 2}
def zelle(k):
    if k.y < 2: return WAND3
    if k.y == 2: return SIMS
    if k.s == 1: return WAND                                    # Korn
    if k.y == 7: return DACH
    return HOLZ2 if k.y == 6 and k.seite else WAND2 if (k.x in (4, 5) and k.seite and k.seite[1]) else HOLZ      # WAND2: Fuge zwischen den Zellen
GEWICHT = {SIMS: 2, WAND2: 2}
def dach(h):
    for x in (1, 5): h.walm(x, x + 3, 3, 6, 7); h.walm(x + 1, x + 2, 4, 5, 8)
def tex(a, fl, u, v, drin):
    if a == WAND3: return beton(C, u, v, a, 2) if fl else 12
    if a == SIMS: return (13 if v < 2 else 12 if v < 6 else 10) if fl else 12
    if a == WAND: return 9 if rnd(u, v) > 120 else 8
    if a == DACH: return falz(B, u / 8, v / 8)
    if a == HOLZ2 and fl: return (9 if v == 0 else 6 if v == 7 else 8 if u % 4 else 7)      # Farbband
    if a == WAND2 and fl: return welle(A, u, v, 0, 1) - (1 if v % 4 == 3 else 0) or 1
    if not fl: return 3
    return welle(A, u, v, 0, 2) if v != 7 else 2
def tapete(u, v, raum): return (12 if u % 2 else 11) if v % 4 else 10
def deckung(p, q, seite, r): return falz(B, p, q)
def boden(x, d):
    if d >= 16: return 'becken', 0
    if d == 15: return 'kaimauer', (0, 1)
    if d in (12, 13): return ('strich', (1, 0)) if d == 13 and x % 4 < 2 else ('asphalt', 0)
    return 'platte', 0
from stil.l07 import bodenbild, RICHTUNG
DUNST = 0
def fernbild():
    z = {}; huegel(z, 66, 5, 13, 12); meer(z, 68, 6, 7, 9)
    for x, b in ((12, 64), (150, 78)):                          # Frachter mit Containern
        for Y in range(62, 71): rechteck(z, x + (Y - 62) // 2, x + b - (Y - 62), Y, Y, 14 if Y < 68 else 6)
        for i in range(3):
            for j in range(b // 9 - 2): rechteck(z, x + 6 + j * 9, x + 13 + j * 9, 58 - i * 4, 61 - i * 4, (2, 10, 5, 11, 12)[(i * 3 + j * 5 + x) % 5]) if (i + j) % 5 or i == 0 else None
        rechteck(z, x + b - 14, x + b - 6, 44, 61, 4); rechteck(z, x + b - 13, x + b - 7, 47, 48, 14)
    return z
N_WAND, N_DACH, N_RAHMEN = P7S, P7R, (11, 12)
SPERRE = 0; REQ_BODEN = {'platte', 'asphalt'}; REQ_ZAHL = 3
REQ_ORTE = ((8, 130), (214, 146), (226, 104), (40, 152), (150, 166))
BAUM = [(60,26,22), (116,44,30), (172,72,40), (220,110,60), (250,164,104), (24,54,84), (40,90,130), (76,136,172), (140,190,210), (20,22,32), (44,60,96), (150,40,48), (208,72,56), (250,150,90), (230,230,220)]
def requisit(x, y):                                             # zwei Container uebereinander, laengs der x-Achse
    X = x - 16
    for i, (y0, f) in enumerate(((3, 7), (13, 2))):
        o = y0 + (X + 12) // 2 if X < 4 else y0 + 16 // 2 - (X - 4) // 2
        if -12 <= X < 4 and o <= y < o + 10: return f - 1 if y == o + 9 or X % 3 == 0 else f + 1 if y == o else f
        if 4 <= X < 12 and o <= y < o + 10: return f - 1 if X % 3 else 10
        if i == 0 and y >= y0 - (0 if X < -4 else 0) - 4 + abs(X + 4) // 2 and y < o and -12 <= X < 12: return f + 2
    return 0
