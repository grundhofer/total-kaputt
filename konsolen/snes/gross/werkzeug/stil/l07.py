"""Level 7 Hafenspeicher: Klinker auf Holzpfeilern, Ladeluken, rotes Ziegeldach. Kai mit Kraenen am Abend."""
from stil.basis import *
FARBE_A = [(62,30,40), (100,46,48), (142,68,58), (184,102,76), (222,150,110)]
FARBE_B = [(96,36,28), (146,60,38), (196,92,52), (238,144,84)]
FARBE_C = [(66,70,88), (104,108,120), (152,152,154), (214,206,192)]
DUNKEL, HELL = (24,20,38), (255,222,150)
SCHATTEN = ((.48, .46, .66), (8, 4, 26))
SAND = [(70,60,76), (106,86,92), (150,120,108), (190,156,124), (226,194,150)]
GRUEN = [(24,44,82), (38,68,110), (64,104,142), (230,160,130)]       # Hafenbecken mit Abendlicht
RUF = [(40,64,60), (58,92,80), (86,126,102), (130,168,130)]
FERN = [(84,72,118), (108,88,130), (138,106,140), (172,130,146), (70,60,106), (34,54,94), (54,84,124), (92,112,146), (240,176,136),
        (90,74,120), (74,62,108), (98,78,122), (128,96,132), (40,34,68), (255,220,140)]
HIMMEL = ((0, (48, 52, 120)), (22, (98, 78, 150)), (42, (190, 104, 142)), (58, (246, 152, 112)), (72, (255, 208, 140)), (208, (255, 208, 140)))
STAUBTON = (1, .94, .92)
BAND_ROT = {1: 8, 7: 9, 4: 4}
ROLLEN = {WAND: (ST_ZIEGEL, S_MAUER), WAND2: (ST_ZIEGEL, S_MAUER), WAND3: (ST_ZIEGEL, S_MAUER), DECK_Z: (ST_FARBE_B, S_HOLZ), SIMS: (ST_STEIN, S_STEIN)}
GEWICHT = {WAND: 1, WAND2: 1, WAND3: 1}
OBEN_WIE = {F_OL: WAND, F_OR: WAND, F_UL: WAND, F_UR: WAND, WAND2: WAND, WAND3: WAND}
def zelle(k):
    if k.y < 3: return (HOLZ if k.y & 1 else HOLZ2) if k.s == 2 else WAND
    if k.y == 3: return SIMS if k.seite else BETON
    if k.y == 6: return DACH
    if k.seite and k.i in (1, 2, 5, 6): return ((F_UL, F_UR), (F_OL, F_OR))[k.y - 4][(k.i - 1) % 4]      # Ladeluken, zwei Bloecke breit
    return WAND2 if k.seite and k.i in (3, 4) and k.y == 5 else WAND
def dach(h): h.walm(1, 8, 2, 9, 6); h.walm(2, 7, 3, 8, 7); h.walm(3, 6, 4, 7, 8)
def tex(a, fl, u, v, drin):
    if a in (HOLZ, HOLZ2):
        if not fl: return 8
        return (6 if u in (0, 7) else 9 if u == 1 else 8 if u % 3 else 7) if not (a == HOLZ and v in (3, 4)) else 10 if v == 4 else 11      # Balken mit Eisenband
    if a == DACH: return pfannen(B, u / 8, v / 8)
    if a == DECK_Z: return 7 if fl else 8
    if a == SIMS: return (13 if v == 0 else 12 if v < 5 else 11 if v < 7 else 10) if fl else 12
    if a in (F_OL, F_OR, F_UL, F_UR) and fl:                    # gruenlich graue Tore mit Kreuz, oben Bogen
        q = u if a in (F_OL, F_UL) else 7 - u; o = a in (F_OL, F_OR)
        if q < 1 or o and v < 2 - (q > 4): return ziegel(A, u, v, a, 2)
        if q == 1 or o and v < 3 - (q > 4): return 13
        if q == 7: return 14
        if not o and v == 7: return 13
        y = v + (0 if o else 8); return 10 if abs((y - 3) * .6 - (q - 1)) < .8 or q in (2, 6) else 12 if v % 3 else 11
    if a == WAND2 and fl: return 15 if 2 < u < 5 and 1 < v < 6 else 14 if 1 < u < 6 and 0 < v < 7 else ziegel(A, u, v, a, 2)
    if a == BETON: return beton(C, u, v, a, 1)
    return ziegel(A, u, v, a, 2) if fl else 3
GLAS = {10, 11, 12, 14}
def deckung(p, q, seite, r): return pfannen(B, p, q)
def boden(x, d):
    if d >= 15: return 'becken', 0
    if d == 14: return 'kaimauer', (0, 1)
    if d == 12: return 'gleis', (1, 0)
    if 1 <= x <= 10 and 1 <= d <= 10: return 'platte', 0
    return 'pflaster', 0
RICHTUNG = {'kaimauer', 'gleis'}
def bodenbild(b, var, u, v, x, d):
    import stil.basis as s
    if b == 'becken': return wasser(P7G, 7, u, v, x, d)
    if b == 'kaimauer': q = v if var[1] else u; q = 7 - q if var[0] + var[1] < 0 else q; return (13 if q < 4 else 11 if q == 4 else 14) if q < 6 else 10, 1
    return s.bodenbild(b, var, u, v, x, d)
DUNST = 0
def fernbild():
    z = {}; huegel(z, 64, 6, 13, 6); rechteck(z, 0, 255, 66, 70, 12); meer(z, 70, 6, 7, 9)
    for x in (20, 84, 150, 214):                                # Kraene
        rechteck(z, x, x + 1, 34, 68, 14); rechteck(z, x + 9, x + 10, 34, 68, 14); rechteck(z, x - 12, x + 26, 33, 34, 14); rechteck(z, x + 3, x + 6, 28, 33, 14); rechteck(z, x + 22, x + 22, 35, 48, 14); [z.__setitem__((x + i, 34 + i * 3 + j), 14) for i in range(1, 10) for j in range(3)]
        for i in range(17): z[x + 5 + i, 28 + i // 4] = 14; z[x + 5 - i, 28 + i // 4] = 14
    for x, b in ((46, 24), (110, 30), (176, 26)):
        for i in range(0, b, 6): rechteck(z, x + i, x + i + 4, 60 - (i % 4), 65, (2, 3, 5)[i // 6 % 3])
    return z
N_WAND, N_DACH, N_RAHMEN = P7S, P7R, (11, 12)
SPERRE = 0; REQ_BODEN = {'pflaster', 'platte'}; REQ_ZAHL = 3
REQ_ORTE = ((4, 100), (214, 150), (226, 108), (30, 150), (160, 170))
from stil.l03 import requisit
BAUM = [(44,30,40), (84,50,44), (130,78,56), (178,116,74), (216,160,104), (244,206,150), (60,56,72), (96,90,104), (142,134,142), (24,18,30), (44,60,96), (30,60,88), (48,96,122), (92,146,160), (255,220,150)]
