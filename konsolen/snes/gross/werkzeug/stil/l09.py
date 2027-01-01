"""Level 9 Drehbruecke: Sandsteintuerme mit Kupferdach auf einem Granitpfeiler. Fluss zwischen Huegeln am Morgen."""
from stil.basis import *
FARBE_A = [(110,76,58), (158,114,80), (204,158,108), (236,200,146), (255,236,194)]
FARBE_B = [(28,82,80), (48,124,112), (86,166,142), (150,212,180)]
FARBE_C = [(74,78,92), (112,116,128), (158,160,166), (206,206,202)]
SCHATTEN = ((.52, .52, .70), (6, 6, 26))
SAND = [(112,104,100), (148,138,124), (186,174,150), (214,204,176), (238,230,206)]      # Kiesbank
GRUEN = [(24,72,104), (40,104,132), (78,148,164), (180,218,214)]                        # Fluss
RUF = [(38,74,46), (62,108,54), (98,146,66), (150,190,90)]                              # Ufer
FERN = [(118,146,164), (146,170,180), (176,196,196), (206,218,208), (96,124,150), (44,92,72), (66,120,80), (102,152,92), (146,184,112),
        (122,158,160), (148,176,178), (92,132,140), (178,200,196), (52,72,92), (255,250,226)]
HIMMEL = ((0, (84, 144, 208)), (28, (140, 188, 226)), (52, (206, 220, 222)), (70, (250, 232, 196)), (208, (250, 232, 196)))
BAND_ROT = {1: 14, 7: 14, 4: 5}
ROLLEN = {SIMS: (ST_BAHN, S_STEIN), WAND3: (ST_ZIEGEL, S_MAUER)}
OBEN_WIE = {WAND2: WAND, WAND3: WAND}
def zelle(k):
    if k.y < 4: return BETON
    if k.y == 4: return SIMS
    return WAND2 if k.z == 4 and k.y == 5 else WAND3 if k.oben else WAND      # Tordurchfahrt in der Mitte
def dach(h): h.walm(0, 1, 3, 5, 7); h.walm(7, 8, 3, 5, 6)
def tex(a, fl, u, v, drin):
    if a == BETON: return quader(C, u, v, u // 8, 1) if fl else 12
    if a == SIMS: return (13 if v < 2 else 12 if v < 3 else 14 if (u % 4) in (0,) else 11 if v < 6 else 10) if fl else (13 if v in (0, 7) and False else 10 + (rnd(u, v) < 40))
    if a == WAND2 and fl:
        r = (u - 3.5) ** 2 + (v - 4) ** 2; return 14 if (r < 10 or v > 3 and 0 < u < 7) else 5 if r < 18 else quader(A, u, v, a, 2)
    if a == WAND3 and fl: return 5 if v < 2 else 14 if u in (3, 4) and 3 < v < 7 else quader(A, u, v, a, 2)
    return quader(A, u, v, a, 2) if fl else 4
def deckung(p, q, seite, r): return falz(B, p, q)
def boden(x, d):
    if 1 <= x <= 12: return 'fluss', 0
    if x in (0, 13): return 'ufer', (1, 0) if x == 0 else (-1, 0)
    if d in (6, 7, 8): return 'pflaster', 0                      # Strasse zur Bruecke
    return 'gras', rnd(x, d, 3) % 3
RICHTUNG = {'ufer'}
def bodenbild(b, var, u, v, x, d):
    import stil.basis as s
    if b == 'fluss': return wasser(P7G, 7, u, v, x, d)
    if b == 'ufer':
        q = u if var[0] else v; q = 7 - q if var[0] + var[1] < 0 else q
        return (3 if q > 5 else 4 if (u * 3 + v) % 5 else 5, 7) if q > 3 else (12 if (u + v) % 7 else 13, 7)
    if b == 'gras': r = rnd(u + (x & 1) * 8, v + (d & 1) * 8, 5); return (13 if r < 9 else 12 if rnd(u // 2 + (x & 1) * 4, v // 2 + (d & 1) * 4, var) > 70 else 11), 7
    return s.bodenbild(b, var, u, v, x, d)
DUNST = 0
def fernbild():
    z = {}; huegel(z, 52, 22, 13, 2); huegel(z, 62, 16, 11, 7); huegel(z, 70, 12, 12, 11); huegel(z, 75, 8, 7, 5, wald=1); return z
def nachbar(a, fl, u, v):                                       # Ufermauern und Leitwerk aus Stein
    if a == P_DACH and fl == OBEN: return 5 if u % 4 != 3 and v % 4 != 3 else 3
    return quader(P7S, u, v, a, 2)
SPERRE = 0; REQ_BODEN = {'gras'}
REQ_ORTE = ((6, 96), (4, 130), (222, 166), (206, 110), (232, 128), (24, 90), (190, 176))
