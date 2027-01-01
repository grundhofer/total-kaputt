"""Level 5 Autohaus: breites Glasband, Sichtbeton, flaches Kupferdach. Allee am Tag."""
from stil.basis import *
FARBE_A = [(24,60,116), (40,100,164), (74,150,206), (134,200,236), (212,240,252)]
FARBE_B = [(32,84,76), (54,126,108), (92,172,142), (156,216,180)]
FARBE_C = [(112,108,112), (158,154,154), (202,198,194), (238,236,228)]
SCHATTEN = ((.52, .54, .70), (4, 6, 24)); MAUER = ST_FENSTER
SAND = [(108,64,48), (152,92,64), (196,128,88), (226,166,120), (246,204,160)]
GRUEN = [(30,78,44), (52,118,52), (86,156,62), (150,206,92)]
RUF = [(56,56,72), (84,84,104), (118,118,138), (164,164,180)]
FERN = [(116,140,160), (142,164,178), (172,190,196), (206,216,214), (90,116,140), (44,96,64), (64,124,72), (98,152,84), (138,184,104),
        (100,160,120), (120,150,184), (146,174,204), (174,198,220), (60,80,100), (255,255,244)]
HIMMEL = ((0, (56, 128, 212)), (36, (116, 180, 236)), (60, (182, 220, 244)), (74, (230, 242, 244)), (208, (230, 242, 244)))
BAND_ROT = {1: 14, 7: 2, 4: 5}
ROLLEN = {DECK_Z: (ST_FARBE_B, S_HOLZ), WAND: (ST_STEIN, S_STEIN), HOLZ: (ST_STEIN, S_STEIN)}
OBEN_WIE = {F_OL: SIMS, F_UL: SIMS}
PAARE = {}
def zelle(k):
    if k.y < 3: return BETON
    if k.y == 3: return SIMS if k.seite else BETON
    if k.y == 6: return DACH
    return (F_OL if k.y == 5 else F_UL) if k.seite and k.i not in (0, k.l - 1) else BETON
def dach(h): h.walm(1, 8, 2, 9, 6); h.walm(2, 7, 3, 8, 7); h.walm(3, 6, 4, 7, 8)
def tex(a, fl, u, v, drin):
    if a in (F_OL, F_UL):
        if not fl: return 13
        if a == F_OL and v == 0 or a == F_UL and v == 7: return 13
        if u == 0: return 12
        s = (u + v + (0 if a == F_OL else 8)) % 16; return 5 if s in (4, 5) else 4 if s in (6, 9) else 2 if v < 3 and a == F_OL else 3 if (v + (a == F_UL) * 8) < 9 else 2
    if a == SIMS: return (13 if v < 3 else 3 if v < 6 else 1) if fl else 12      # blaues Leuchtband
    if a == DACH: return falz(B, u / 8, v / 8)
    if a == DECK_Z: return (9 if u % 4 == 0 else 8) if not fl else 7
    return (11 if u == 7 or v == 7 else beton(C, u, v, a, 2)) if fl else 12
GLAS = {1, 2, 3, 4, 5}
def deckung(p, q, seite, r): return falz(B, p, q)
def boden(x, d):
    if d in (13, 14, 15): return ('strich', (1, 0)) if d == 14 and x % 4 < 2 else ('asphalt', rnd(x, d) & 1)
    if d in (12, 16): return 'gehweg', 0
    if 1 <= x <= 12 and 1 <= d <= 11: return ('strich', (0, 1)) if d > 9 and x % 3 == 0 else ('platte', 0)
    return 'wiese', rnd(x, d, 3) % 3
DUNST = 0
def fernbild():
    z = {}; stadt(z, ((13, 76, 30), (12, 78, 20)), 8, (0, 0), (10, 14, 18)); huegel(z, 72, 10, 6, 3, wald=1)
    for X in range(256):
        for Y in range(66, 78):
            if z.get((X, Y)) == 6 and rnd(X // 2, Y // 2) > 150: z[X, Y] = 7
    return z
REQ_ORTE = ((8, 146), (56, 178), (150, 178), (216, 156), (228, 112), (2, 104), (104, 184), (186, 178))
