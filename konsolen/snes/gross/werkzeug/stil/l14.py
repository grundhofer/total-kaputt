"""Level 14 Pilz: weißer Betonschaft, orange Kanzel mit Fensterband, dunkles Kegeldach. Herbsttag auf dem Hügel."""
from stil.basis import *
FARBE_A = [(110,114,132), (156,160,172), (200,202,206), (232,232,226), (255,252,240)]
FARBE_B = [(48,58,78), (78,92,112), (120,138,152), (184,198,200)]      # das Dach: Dachkeile kippen immer in Verlauf B
FARBE_C = [(130,46,24), (190,78,28), (238,126,44), (255,186,96)]
DUNKEL, HELL = (24,32,54), (255,250,220)
SCHATTEN = ((.56, .60, .76), (4, 6, 24)); MAUER = ST_PUTZ
SAND = [(98,68,50), (142,102,64), (190,146,86), (220,182,116), (242,214,156)]
GRUEN = [(78,78,34), (120,112,38), (164,142,48), (208,176,72)]       # Herbstwiese
RUF = [(92,36,34), (142,54,38), (190,84,50), (228,130,74)]
FERN = [(96,124,154), (118,144,170), (142,166,186), (172,190,202), (86,110,138), (120,82,50), (158,104,54), (190,134,66), (216,168,94),
        (126,148,172), (150,170,188), (176,192,204), (204,212,216), (70,82,96), (255,246,214)]
HIMMEL = ((0, (52, 108, 184)), (28, (98, 152, 212)), (54, (166, 200, 226)), (74, (228, 228, 212)), (208, (228, 228, 212)))
STAUBTON = (1, .98, .94)
BAND_ROT = {1: 11, 7: 12, 4: 6}; GLAS = {14, 7, 15}
ROLLEN = {SIMS: (ST_STEIN, S_STEIN), F_OL: (ST_FENSTER, S_STEIN), WAND3: (ST_PUTZ, S_MAUER), HOLZ2: (ST_STEIN, S_STEIN)}
OBEN_WIE = {F_OL: SIMS, WAND3: WAND}; PAARE = {}
def zelle(k):
    if k.y == 6: return SIMS
    if k.y == 7: return F_OL if k.seite and 0 < k.i < k.l - 1 else HOLZ2
    if k.seite and k.i == 1 and k.y & 1: return WAND3           # Treppenhausfenster
    return WAND
def dach(h): h.walm(3, 6, 1, 6, 8); h.walm(4, 5, 2, 5, 9)
def tex(a, fl, u, v, drin):
    if a == SIMS: return (13 if v < 2 else 12 if v < 5 else 11 if v < 7 else 10) if fl else 12
    if a == HOLZ2: return (12 if u not in (0, 7) else 11) if fl else 12
    if a == F_OL and fl: return 13 if v == 0 else 10 if v == 7 else 9 if u == 0 else 15 if (u + v) % 7 == 1 else 7 if v < 4 else 8
    if a == WAND3 and fl: return (14 if v % 7 else 5) if 3 <= u <= 4 and 1 <= v <= 6 else 2 if u in (2, 5) and 1 <= v <= 6 else putz(A, u, v, 1, 3)
    if a == DACH: return schiefer(B, u / 8, v / 8)
    return (1 if u == 7 and v % 2 else 2 if v == 7 else putz(A, u, v, a, 3)) if fl else 4      # Schalungsfugen
def deckung(p, q, seite, r): return schiefer(B, p, q)
def boden(x, d):
    if 3 <= x <= 8 and 5 <= d <= 12: return 'platte', 0
    if 5 <= x <= 6 and d > 12: return 'kies', 0
    return 'wiese', rnd(x, d, 3) % 3
def bodenbild(b, var, u, v, x, d):                               # Kies und Platte grau: hier liegt Grau in Verlauf B
    import stil.basis as s
    c, pal = s.bodenbild(b, var, u, v, x, d); return (c - 4 if pal == 1 and 10 <= c <= 13 else c), pal
DUNST = 0; HAEUSER = ()
def fernbild():
    z = {}; huegel(z, 66, 22, 13, 4); huegel(z, 72, 16, 11, 9); huegel(z, 80, 14, 8, 17, wald=1); huegel(z, 88, 10, 7, 23, wald=1); return z
REQ_BODEN = {'wiese'}; REQ_ZAHL = 5; SPERRE = 0
REQ_ORTE = ((6, 112), (20, 168), (216, 164), (222, 116), (176, 176), (2, 142), (96, 180), (190, 144))
BAUM = [(70,34,26), (120,52,28), (176,82,32), (220,122,44), (244,170,70), (255,212,120), (60,38,34), (96,62,42), (140,92,56), (28,24,40), (44,60,96), (150,40,48), (208,72,56), (250,150,90), (190,214,232)]
