"""Level 1 Pfahlhaus: rote Bretter, Strohdach, Granitbeine. Strand mit Stegen im Watt, frueher Morgen."""
from stil.basis import *
FARBE_A = [(92,34,44), (142,50,50), (190,74,60), (224,112,82), (250,166,120)]
FARBE_B = [(110,74,48), (164,118,66), (214,170,92), (248,218,140)]
FARBE_C = [(82,84,104), (124,128,146), (172,176,186), (216,220,220)]
DUNKEL, HELL = (38,26,46), (255,246,214)
SCHATTEN = ((.52, .50, .70), (12, 8, 30)); MAUER = ST_LATTE
SAND = [(128,104,112), (168,138,128), (206,174,146), (232,204,168), (252,232,200)]
GRUEN = [(50,96,120), (78,132,148), (124,172,176), (214,228,214)]    # Watt und Meer
RUF = [(60,84,104), (92,122,136), (134,164,168), (186,206,196)]
FERN = [(140,136,168), (164,156,180), (190,178,190), (216,200,200), (112,120,156), (62,104,130), (96,142,158), (150,184,184), (232,224,206),
        (88,116,120), (120,146,136), (168,150,170), (206,176,180), (74,72,104), (255,244,214)]
HIMMEL = ((0, (96, 132, 196)), (24, (150, 164, 208)), (44, (226, 180, 184)), (60, (252, 208, 164)), (72, (255, 234, 190)), (208, (255, 234, 190)))
STAUBTON = (1, .97, .97)
ROLLEN = {WAND2: (ST_FENSTER, S_MAUER), WAND3: (ST_STEIN, S_STEIN)}
OBEN_WIE = {WAND2: WAND}
def zelle(k):
    if k.y < 3: return WAND3
    if k.y == 3: return HOLZ if k.seite else HOLZ2
    if k.y == 7: return DACH
    return WAND2 if k.y == 5 and k.i in (1, 4) and k.seite else WAND
def dach(h): h.walm(2, 7, 2, 7, 7); h.walm(3, 6, 3, 6, 8); h.walm(4, 5, 4, 5, 9)
def tex(a, fl, u, v, drin):
    if a == WAND3: return quader(C, u, v, a, 1) if fl else 12
    if a in (HOLZ, HOLZ2): return bretter(B, u, v, a - HOLZ, 1, 0)
    if a == DACH: return stroh(B, u / 8, v / 8)
    if a == WAND2 and fl: return fenster(13, 14, 3, u, v, 1, 1, 6, 1, 11) if v < 7 else 13
    return bretter(A, v if fl else u, u if fl else v, a, 2) if not fl else (1 if u == 7 else bretter(A, u, v, 0, 2))
def deckung(p, q, seite, r): return stroh(B, p, q)
def boden(x, d):
    if d >= 14 or x >= 21 or (d == 13 and x % 5 < 2): return ('bretter', (0, 1)) if x in (12, 13) and d > 13 else ('watt', 0)
    if x in (12, 13): return 'bretter', (0, 1)
    if d == 0 or x == 0: return 'bretter', (1, 0) if d == 0 else (0, 1)
    return 'strand', 0
RICHTUNG = {'bretter'}
def bodenbild(b, var, u, v, x, d):
    import stil.basis as s
    return wasser(P7G, 7, u, v, x, d) if b == 'watt' else s.bodenbild(b, var, u, v, x, d)
DUNST = 0
def fernbild():
    z = {}; meer(z, 58, 6, 7, 9)
    for x, b, h in ((18, 26, 9), (196, 40, 11)):                # Duenen mit Pfahlhuetten
        for X in range(x, x + b):
            for Y in range(60 - int(h * math.sin((X - x) / b * math.pi) ** .6), 60): z[X, Y] = 11
    for x in (60, 172): rechteck(z, x, x + 9, 52, 57, 12); rechteck(z, x + 1, x + 1, 58, 62, 14); rechteck(z, x + 8, x + 8, 58, 62, 14); [z.__setitem__((X, Y), 13) for Y in range(47, 52) for X in range(x - 1 + (51 - Y), x + 11 - (51 - Y))]
    return z
def nachbar(a, fl, u, v):                                       # Bootshaus, graublau gestrichen
    if a == P_DACH: return (4 if u % 4 else 3) if fl == OBEN else 3 if v < 2 else 2
    if a in (P_FO, P_FU) and fl and 1 < u < 6: return 14 if 1 < v < 7 else 13
    return bretter(RUFR, u, v, a & 1, 2)
RUFR = P7R
SPERRE = 0; REQ_BODEN = {'strand', 'watt'}; REQ_ZAHL = 3
BAUM = [(60,40,48), (108,64,56), (160,98,70), (208,142,96), (236,190,136), (250,226,180), (40,70,96), (60,110,136), (110,160,176), (28,24,40), (44,60,96), (150,40,48), (208,72,56), (250,150,90), (214,232,228)]
REQ_ORTE = ((10, 160), (208, 164), (120, 178), (20, 96), (170, 176), (60, 176))
def requisit(x, y):                                             # Ruderboot, laengs der x-Achse
    X = x - 16; q = y - 18 - X // 2
    if -13 <= X <= 12:
        w = 5 * (1 - (X / 13.5) ** 2) ** .5
        if -w <= q <= w * .6: return 13 if q < -w + 1.2 or q > w * .6 - 1.2 else 1 if X % 7 else 4
        if w * .6 < q <= w * .6 + 4 - abs(X) * .16: return 12 if q < w * .6 + 2 else 11
    return 0
