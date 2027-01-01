"""Level 2 Eckladen: roter Ziegel unten, Ocker oben, Markise, rotes Pfannendach. Marktplatz am Mittag."""
from stil.basis import *
FARBE_A = [(120,82,40), (174,124,54), (222,170,78), (246,206,116), (255,236,174)]
FARBE_B = [(104,34,34), (156,52,42), (206,84,58), (244,140,96)]
FARBE_C = [(104,100,112), (154,150,156), (206,200,196), (246,240,228)]
SCHATTEN = ((.50, .48, .66), (8, 6, 28)); MAUER = ST_PUTZ
SAND = [(96,92,120), (132,132,164), (172,178,206), (206,214,232), (236,242,250)]     # Nachbar: hellblau
GRUEN = [(30,70,52), (52,112,60), (92,156,70), (150,204,96)]
RUF = [(60,60,84), (92,92,116), (130,130,150), (178,178,190)]
FERN = [(120,132,164), (150,158,184), (184,188,202), (214,214,216), (96,112,150), (170,120,110), (206,156,120), (224,196,140), (84,128,104),
        (128,164,128), (150,170,200), (172,190,214), (194,208,226), (72,84,118), (255,252,240)]
HIMMEL = ((0, (40, 104, 200)), (34, (92, 160, 232)), (58, (160, 208, 244)), (74, (220, 238, 248)), (208, (220, 238, 248)))
ROLLEN = {WAND2: (ST_ZIEGEL, S_HOLZ), WAND3: (ST_ZIEGEL, S_HOLZ), SIMS: (ST_FARBE_B, S_HOLZ), HOLZ: (ST_STEIN, S_STEIN), HOLZ2: (ST_FENSTER, S_MAUER)}
OBEN_WIE = {F_OL: WAND, F_OR: WAND, HOLZ2: WAND}
def zelle(k):
    if k.y < 3:
        if k.s == 4: return F_UL if k.y == 2 else F_UR
        return WAND3 if not k.seite else WAND2
    if k.y == 3: return SIMS if k.seite and k.z in (2,) else HOLZ
    if k.y == 7: return DACH
    if k.s == 4 or (k.seite and k.y == 5 and k.i % 3 == 1): return HOLZ2 if k.s != 4 else F_OL
    return WAND
PAARE = {}
def dach(h): h.walm(1, 8, 2, 9, 7); h.walm(2, 7, 3, 8, 8); h.walm(3, 6, 4, 7, 9)
def tex(a, fl, u, v, drin):
    if a in (WAND2, WAND3): return ziegel(B, u, v, a, 1) if fl else 12
    if a == SIMS: return 12 if not fl else 14 if v == 7 else (13 if u % 4 < 2 else 8) if v < 5 else (12 if u % 4 < 2 else 7)
    if a == HOLZ: return (13 if v < 2 else 12 if v < 6 else 10) if fl else 11
    if a == DECK_Z: return 8 if fl != OBEN or (u + v) % 4 else 7
    if a == DACH: return pfannen(B, u / 8, v / 8)
    if a in (F_UL, F_UR) and fl:                                # Schaufenster
        if a == F_UL and v < 3: return 13 if v == 2 else 7
        if v == 7 and a == F_UR: return 11
        return 13 if u == 0 else 15 if (u + v) % 8 in (3, 4) else 14 if (u * 3 + v) % 11 else 11
    if a in (F_OL, HOLZ2) and fl: return fenster(13, 14, 3, u, v, 1, 0, 6, 1, 11) if v < 7 else 7      # Fenster mit rotem Blumenkasten
    return putz(A, u, v, a, 3) if fl else 13
def deckung(p, q, seite, r): return pfannen(B, p, q)
def boden(x, d):
    if x in (18, 19) or d in (17, 18): return 'rinne' if False else 'pflaster', 0
    if (x + d) % 6 == 0 and not (1 <= x <= 10 and 1 <= d <= 10): return 'gehweg', 0
    return 'pflaster', 0
FARBIG = (6, 7, 8, 11)
HAEUSER = ((-8, 6, 4, 4, 4, 0), (-7, 0, 3, 4, 3, 1), (-9, 12, 5, 3, 3, 1), (-3, -8, 3, 3, 3, 1), (2, -6, 3, 3, 4, 0), (7, -6, 3, 4, 3, 1), (12, -7, 4, 4, 4, 0), (18, -5, 3, 3, 3, 1), (20, 0, 4, 4, 4, 0))
def fern_haus(was, art, u, v, fl):
    s = was[1]
    if was[0] == 'dach': return 6 if fl != RECHTS else 14
    w = 8 if s & 1 else 7
    return 14 if 2 <= u <= 5 and 1 <= v <= 5 and v != 3 else w if fl == LINKS else 6
DUNST = 0
def fernbild():
    z = {}; huegel(z, 66, 12, 10, 4)
    for x, b, h in ((34, 18, 26), (150, 14, 20), (228, 16, 24)): rechteck(z, x, x + b, 76 - h, 80, 13); [z.__setitem__((X, Y), 11) for Y in range(76 - h - b // 2, 76 - h) for X in range(x + (76 - h - Y), x + b + 1 - (76 - h - Y))]
    for x, y, r in ((60, 22, 9), (72, 26, 7), (50, 27, 6), (190, 34, 8), (204, 37, 6)):      # Wolken
        for Y in range(y - r, y + 3):
            for X in range(x - r, x + r + 1):
                if (X - x) ** 2 + ((Y - y) * 1.5) ** 2 < r * r: z[X, Y] = 15 if Y < y else 13
    return z
N_WAND, N_DACH, N_RAHMEN = P7S, P7R, (7, 8)
SPERRE = 0; REQ_BODEN = {'pflaster', 'gehweg'}
REQ_ORTE = ((8, 150), (208, 160), (110, 176), (228, 120), (4, 104), (160, 172), (60, 172))
BAUM = [(60,34,40), (120,40,40), (190,56,50), (236,92,70), (255,150,110), (92,62,46), (140,98,64), (190,144,92), (60,110,60), (28,24,40), (44,60,96), (120,176,80), (236,160,60), (250,210,90), (246,240,228)]
def requisit(x, y):                                             # Marktstand mit gestreiftem Schirm
    X = x - 16
    if 6 <= y < 15 and abs(X + .5) <= (y - 4) * 1.35: return (15 if int((X + 16) / max(1, (y - 4) * .55)) & 1 else 3) - (0 if X < 3 else 1)
    if 15 <= y < 17 and abs(X + .5) < 13 and X % 4 < 3: return 2 if (X // 4) & 1 else 15
    if X in (-10, 9) and y < 29 and y > 16: return 7
    if 21 <= y < 24 and abs(X + .5) < 11: return (12, 13, 14, 3, 9)[(X + 12) // 3 % 5] if y < 23 or X % 3 else 6
    if 24 <= y < 29 and abs(X + .5) < 11: return 7 if X % 4 else 6
    return 0
