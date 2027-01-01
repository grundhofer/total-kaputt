"""Level 8 Strandhotel: weiss und mint auf Sandsteinpfeilern, Markisenband, Dachterrasse mit Becken. Strand, heller Tag."""
from stil.basis import *
FARBE_A = [(28,92,100), (54,140,140), (100,190,176), (160,226,206), (222,250,234)]
FARBE_B = [(126,82,54), (178,126,80), (222,176,120), (250,218,166)]
FARBE_C = [(120,126,148), (176,182,196), (224,228,232), (252,252,248)]
DUNKEL, HELL = (24,44,72), (255,250,228)
SCHATTEN = ((.56, .60, .78), (4, 8, 26))
MAUER = ST_PUTZ
SAND = [(150,112,92), (190,150,108), (226,192,136), (244,216,162), (254,236,192)]
GRUEN = [(16,92,140), (32,130,172), (72,176,200), (190,236,238)]     # hier: das Meer
RUF = [(150,56,56), (204,82,66), (240,128,86), (255,186,128)]
FERN = [(150,168,196), (176,190,210), (200,212,224), (226,234,240), (120,150,186), (28,100,150), (44,130,174), (84,172,200), (170,224,234),
        (90,140,120), (120,166,134), (158,192,152), (226,206,160), (60,90,120), (255,255,250)]
HIMMEL = ((0, (44, 120, 208)), (30, (92, 168, 232)), (56, (168, 216, 244)), (72, (226, 242, 246)), (208, (226, 242, 246)))
RAUM_UNTEN = [(120,96,80), (170,140,104), (212,184,136), (240,220,176), (255,244,212)]
RAUM_OBEN = [(130,84,92), (180,124,122), (222,168,150), (248,212,186), (255,240,220)]
STAUBTON = (1.0, .98, .94); STAUB = 1.02
BAND_ROT = {1: 14, 7: 11, 4: 5}
ROLLEN = {WAND3: (ST_FARBE_B, S_HOLZ), SIMS: (ST_FARBE_B, S_HOLZ), HOLZ: (ST_STEIN, S_STEIN), HOLZ2: (ST_PUTZ, S_MAUER), DACH: (ST_STEIN, S_STEIN), DECK_Z: (ST_STEIN, S_STEIN)}
OBEN_WIE = {F_OL: WAND, F_OR: WAND, F_UL: WAND, F_UR: WAND, WAND2: WAND}
def zelle(k):
    if k.y < 3: return WAND3 if k.s == 1 else BETON
    if k.y == 3: return SIMS if k.seite else BETON
    if k.y == 6: return HOLZ2 if 3 <= k.x <= 6 and 4 <= k.z <= 7 else HOLZ if k.seite else DACH      # Becken auf der Terrasse
    if k.i in (1, 2, 4, 5, 7, 8) and k.seite: return ((F_UL, F_UR), (F_OL, F_OR))[k.y - 4][k.i % 3 - 1]
    return WAND
def dach(h):
    h.kante(0, 9, 0, 9, 7)
    for x in (7, 8):
        for z in (7, 8): h.setz(x, 7, z, DECK_Z); h.setz(x, 8, z, DECK_Z)      # Aufbau: Treppenhaus
def tex(a, fl, u, v, drin):
    if a == WAND3: return quader(B, u, v, a, 2) if fl else 9
    if a == SIMS:                                               # Markise: Streifen, unten ein Schatten
        if not fl: return 12
        return 14 if v == 7 else ((13 if v < 6 else 12) if u % 4 < 2 else (8 if v < 6 else 7)) if v else 13
    if a == BETON: return beton(C, u, v, a) if fl else 11
    if a == HOLZ2: return ((4 if (u + 2 * v) % 7 == 0 else 3 if (u * 3 + v) % 5 else 2) if not fl else putz(A, u, v, a))
    if a in (DACH, HOLZ):
        if fl: return 13 if v < 5 else 11
        return 11 if u == 7 or v == 7 else 12
    if a == DECK_Z: return 13 if not fl or v == 0 or v == 7 else (12 if u % 2 else 3) if v > 1 else 12      # Gelaender
    if a in (F_OL, F_OR, F_UL, F_UR) and fl:
        q = u if a in (F_OL, F_UL) else 7 - u
        if a in (F_OL, F_OR): return 4 if v < 2 or q < 1 else 13 if v == 2 or q == 1 else 14 if (u + v) % 6 > 1 else 11
        if v > 3: return 13 if v == 4 or v == 7 else 12 if u % 2 == 0 else 2      # Balkon
        return 4 if q < 1 else 13 if q == 1 else 14 if (u + v) % 6 > 1 else 11
    return putz(A, u, v, a, 3) if fl else 13
def boden(x, d):
    if d >= 17: return 'meer', 0
    if d == 16: return 'saum', (0, 1)
    if 1 <= x <= 10 and 1 <= d <= 10: return 'platte', 0
    if d == 12: return 'bretter', (1, 0)                        # Holzweg
    return 'strand', 0
RICHTUNG = {'saum', 'bretter'}
def bodenbild(b, var, u, v, x, d):
    import stil.basis as s
    if b == 'meer': return wasser(P7G, 7, u, v, x, d)
    if b == 'saum':
        q = (v if var[1] else u); q = 7 - q if var[0] + var[1] < 0 else q; r = 3 + (1 if (u + v) % 5 < 2 else 0)
        return (9, 7) if q in (r, r + 1) else wasser(P7G, 7, u, v, x, d) if q > r else (2, 7)
    if b == 'platte': return (12 if (u == 7 or v == 7) else 13), 1
    if b == 'bretter': return s.b_bretter(u, v, x, d, rnd(u, v, 5), var[0] != 0)
    return s.bodenbild(b, var, u, v, x, d)
DUNST = 0; GRENZE = 1
def fernbild():
    z = {}; meer(z, 60, 6, 7, 9); insel = {}; huegel(insel, 60, 14, 1, 21)
    for (X, Y), f in insel.items():
        if Y < 60 and (X < 62 or X > 212) and Y >= 60 - min(12, (62 - X if X < 62 else X - 212) // 2): z[X, Y] = 11 if Y < 57 else 10
    for x, y in ((104, 66), (176, 70), (150, 64)):              # Segel
        for i in range(6):
            for X in range(x - i // 2, x + 1): z[X, y - 6 + i] = 15
        rechteck(z, x - 3, x + 3, y, y, 14)
    return z
def fern_haus(was, art, u, v, fl): return 13
SPERRE = 0; REQ_BODEN = {'strand'}
REQ_ORTE = ((6, 100), (222, 108), (10, 150), (196, 150), (150, 168), (228, 150), (60, 176), (100, 180), (30, 120), (180, 120), (120, 168), (2, 176))
BAUM = [(20,60,56), (28,96,70), (52,134,76), (100,172,84), (164,208,104), (214,232,140), (92,62,46), (140,98,64), (188,142,92), (28,24,40), (44,60,96), (150,40,48), (208,72,56), (250,150,90), (190,214,232)]
def requisit(x, y):                                             # Palme
    s = 15 + round(2.2 * math.sin(y / 11))
    if 9 <= y < 31 and s <= x <= s + 1: return 9 if x == s and y % 3 else 8 if y % 3 else 7
    for w, l in ((-2.9, 12), (-2.3, 11), (-1.57, 8), (-.8, 11), (-.25, 12), (.35, 10), (2.8, 10)):
        for i in range(int(l * 2)):
            q = i / 2; X = 16 + math.cos(w) * q; Y = 9 + math.sin(w) * q * .7 + q * q * .055
            if abs(x - X) < .8 and 0 <= y - Y < 2.2 - q * .1: return 5 if y - Y < .8 and w < 0 else 3 if w < .3 else 2
    return 0
