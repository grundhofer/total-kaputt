"""Level 6 Uhrturm: dunkler Klinker, grosse Uhr, Kupferhaube, erleuchtete Fenster. Altstadt bei Nacht."""
from stil.basis import *
FARBE_A = [(44,26,46), (74,38,54), (110,56,64), (150,84,80), (196,130,110)]
FARBE_B = [(22,58,72), (36,92,98), (62,132,124), (118,184,162)]
FARBE_C = [(50,54,84), (78,84,116), (116,122,150), (184,188,204)]
DUNKEL, HELL = (16,14,34), (255,222,120)
LEUCHTET = 1; SCHATTEN = ((.52, .52, .74), (2, 2, 16))
SAND = [(56,50,80), (80,70,100), (110,96,122), (142,126,146), (180,166,178)]
GRUEN = [(20,40,56), (30,58,66), (46,80,76), (74,112,94)]
RUF = [(58,32,54), (86,44,62), (120,62,74), (160,92,90)]
FERN = [(40,42,80), (52,54,96), (66,68,112), (84,86,130), (34,36,72), (46,40,80), (62,52,92), (30,44,72), (44,60,84),
        (30,30,66), (26,28,64), (36,38,78), (50,52,96), (18,18,44), (255,220,130)]
HIMMEL = ((0, (10, 12, 40)), (30, (20, 24, 66)), (56, (40, 44, 100)), (76, (74, 72, 136)), (208, (74, 72, 136)))
STAUBTON = (.62, .64, .82)
BAND_ROT = {1: 4, 7: 13, 4: 4}
ROLLEN = {WAND2: (ST_ZIEGEL, S_MAUER), WAND3: (ST_STEIN, S_STEIN), HOLZ: (ST_FENSTER, S_MAUER)}
def zelle(k):
    if k.y >= 6: return {(6, 1): F_UL, (6, 2): F_UR, (7, 1): F_OL, (7, 2): F_OR}.get((k.y, k.i), BETON) if k.seite else BETON
    if k.y == 0: return WAND3
    return HOLZ if k.seite and k.i in (1, 2) and (k.y, k.i) in ((1, 1), (2, 2), (3, 1), (4, 2)) else WAND2 if k.y == 5 else WAND      # Treppenlicht
def dach(h): h.walm(4, 7, 2, 5, 8); h.walm(5, 6, 3, 4, 9)
OBEN_WIE = {F_OL: BETON, F_OR: BETON, F_UL: BETON, F_UR: BETON, WAND2: WAND, HOLZ: WAND}
def tex(a, fl, u, v, drin):
    if a in (F_OL, F_OR, F_UL, F_UR) and fl:                    # Zifferblatt ueber vier Bloecke, zehn nach zehn
        x = u - 7.5 if a in (F_OL, F_UL) else u + .5; y = v - 7.5 if a in (F_OL, F_OR) else v + .5; r = math.hypot(x, y)
        if r > 7.6: return 11
        if r > 6.4: return 13
        if r < 1.2: return 14
        if y < 0 and (abs(x * .55 + y * .84 * -1 * (-1 if x > 0 else 1) * 0 + 0) >= 0) and abs(y + abs(x) * .62) < .8 and abs(x) < (5.2 if x > 0 else 3.8): return 14
        w = math.atan2(y, x) * 6 / math.pi; return 14 if r > 4.9 and abs(w - round(w)) < .22 else 15
    if a == BETON: return (13 if v in (0, 7) else beton(C, u, v, a, 1)) if fl else 12
    if a == WAND3: return quader(C, u, v, a, 1) if fl else 12
    if a == WAND2 and fl: return 12 if v > 5 else 11 if v == 5 else ziegel(A, u, v, a, 2)
    if a == HOLZ and fl: return (13 if u in (1, 6) or v in (0, 7) else 15) if 1 <= u <= 6 and u not in () and (v or 2 < u < 5) else ziegel(A, u, v, a, 2)
    return ziegel(A, u, v, a, 2) if fl else 3
def deckung(p, q, seite, r): return falz(B, p, q)
def boden(x, d):
    if x in (12, 13) or d in (12, 13): return 'gehweg', 0
    return 'pflaster', 0
HAEUSER = ((-8, 6, 4, 4, 4, 0), (-7, 0, 3, 4, 5, 1), (-9, 12, 5, 3, 3, 1), (-3, -8, 3, 3, 5, 1), (2, -6, 3, 3, 4, 0), (7, -6, 3, 4, 5, 1), (12, -7, 4, 4, 4, 0), (18, -5, 3, 3, 5, 1), (20, 0, 4, 4, 3, 0))
def fern_haus(was, art, u, v, fl):
    s = was[1]
    if was[0] == 'dach': return 7 if fl == OBEN else 6 if fl == LINKS else 5
    return (15 if s in (2, 3, 4, 7) else 14) if 2 <= u <= 5 and 1 <= v <= 5 and u != 6 else 3 if fl == LINKS else 1
DUNST = 0
def fernbild():
    z = {}; w = random.Random(4)
    for _ in range(34): z[w.randrange(256), w.randrange(4, 52)] = w.choice((15, 4, 4))
    for Y in range(30, 46):                                     # Mondsichel
        for X in range(206, 222):
            if (X - 213.5) ** 2 + (Y - 37.5) ** 2 < 50 and (X - 217) ** 2 + (Y - 35.5) ** 2 > 40: z[X, Y] = 15
    stadt(z, ((12, 78, 40), (11, 82, 26)), 14, (.10, .20), (8, 10, 12, 16))
    for x, h in ((70, 44), (182, 50)): rechteck(z, x, x + 7, 78 - h, 84, 11); [z.__setitem__((X, Y), 11) for Y in range(66 - h, 78 - h) for X in range(x + (78 - h - Y) // 3, x + 8 - (78 - h - Y) // 3)]
    return z
REQ_BODEN = {'pflaster', 'gehweg'}; REQ_ZAHL = 4; SPERRE = 0
REQ_ORTE = ((14, 150), (208, 160), (110, 178), (230, 116), (4, 100), (60, 170))
from stil.l04 import requisit, BAUM
