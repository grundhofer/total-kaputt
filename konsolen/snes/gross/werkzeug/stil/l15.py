"""Schadenskarte 15 Werk: Ziegelschornstein mit weißen Ringen, Gastank, Wasserturm, Laden, Lager. Heller Mittag auf dem Werkhof. Szene 16 benutzt dieselben Kacheln in anderen Farben (l16.py)."""
from stil.basis import *
FARBE_A = [(88,34,30), (140,58,40), (190,88,54), (226,128,78), (250,182,128)]
FARBE_B = [(26,66,104), (44,104,146), (92,156,190), (178,220,232)]
FARBE_C = [(82,84,96), (128,130,138), (180,178,174), (238,234,222)]
DUNKEL, HELL = (28,26,42), (255,238,150)
SCHATTEN = ((.52, .52, .68), (6, 6, 26))
SAND = [(116,92,78), (164,136,104), (208,180,136), (236,214,170), (252,240,206)]      # Haus und Kiosk
GRUEN = [(24,60,120), (40,96,176), (92,150,220), (190,222,246)]      # blaue Autos
RUF = [(120,28,30), (184,44,38), (232,92,54), (255,170,104)]         # Dächer, Tankwagen
FERN = [(150,164,184), (168,180,196), (186,196,206), (208,214,216), (136,150,172), (98,110,128), (118,130,146), (140,150,162), (166,174,180),
        (152,166,186), (134,148,170), (118,132,156), (172,150,140), (74,82,100), (255,240,190)]
HIMMEL = ((0, (74, 138, 204)), (28, (126, 176, 222)), (54, (190, 212, 226)), (74, (236, 226, 200)), (208, (236, 226, 200)))
STAUBTON = (1, .97, .92)
ROLLEN = {WAND2: (ST_PUTZ, S_STEIN), WAND3: (ST_STEIN, S_STEIN), F_UL: (ST_FARBE_B, S_STEIN), F_OL: (ST_FENSTER, S_STEIN), HOLZ2: (ST_PUTZ, S_STEIN), HOLZ: (ST_FARBE_B, S_HOLZ), DACH: (ST_FARBE_B, S_STEIN)}
GEWICHT = {F_UL: 0}
OBEN_WIE = {F_OL: HOLZ2, WAND2: WAND}; PAARE = {}
def zelle(k):
    n = k.ding
    if n == 'SCHORNSTEIN': return SIMS if k.y == 7 else WAND2 if k.y in (3, 5) else WAND
    if n == 'GASTANK': return WAND3
    if n == 'WASSERTURM': return BETON if k.y < 4 else F_UL
    if n == 'HALLE': return DACH if k.y == 4 else BETON
    if k.s == 2: return HOLZ                                    # Dach von Laden und Lager
    return F_OL if n == 'LADEN' and k.y == 0 and k.seite and 0 < k.i < k.l - 1 or n == 'LAGER' and k.seite and k.y == 0 and k.i == 1 else HOLZ2
def dach(h):
    for (x0, x1), y, (z0, z1) in {15: (((6, 9), 6, (0, 2)),), 16: (((0, 3), 6, (6, 9)),)}[h.nr]: h.walm(x0, x1, z0, z1, y)      # Kegel auf dem Wasserturm
def ding_art(n, x, y, z, w, h, t):
    """Bild der Dinge ausserhalb des Kerns: x, y, z im Ding, w, h, t seine Masse"""
    if n == 'AUTO': return P_FU if x else PUTZ2                 # vorn, hinten
    if n == 'TANKWAGEN': return P_SIMS
    if y == h - 1: return P_DACH
    return P_FO if (x + z) & 1 and (n == 'KIOSK' or y) else PUTZ
def tex(a, fl, u, v, drin):
    if a == WAND2: return ziegel(C, u, v, a, 2) if fl else 13
    if a == SIMS: return (13 if v < 2 else 14 if v < 4 else 1 if v < 6 else 2) if fl else (14 if 2 <= u <= 5 and 2 <= v <= 5 else 13)
    if a == WAND3:                                              # Gastank: heller Kessel, Gurte, Warnraute
        if not fl: return 13 if v < 4 else 12
        if u in (0, 7): return 11
        if abs(u - 3.5) + abs(v - 3.5) < 3: return 15 if abs(u - 3.5) + abs(v - 3.5) < 2 else 14
        return 13 if v < 3 else 12 if v < 6 else 11
    if a == BETON:                                              # Stahlgerüst: Kreuzverband
        if not fl: return 11 if (u + v) % 4 else 12
        return 12 if u in (0, 1) else 10 if u in (6, 7) else 13 if u == v or u == 7 - v else 11
    if a == F_UL: return (6 if u == 7 or v == 7 else 9 if v == 0 else 8 if u < 3 else 7) if fl else 8
    if a == F_OL and fl: return 13 if v in (0, 7) or u == 0 else 15 if (u + v) % 6 < 2 else 9 if v < 4 else 8
    if a == HOLZ2: return (11 if v == 7 or (u == 7 and v % 2) else 12 + (rnd(u, v, a) > 200)) if fl else 12
    if a == HOLZ: return ((3 if u % 4 < 2 else 5) if v < 6 else 2) if fl else welle(A, u, v, a, 2)      # Markise, oben Blech
    if a == DACH: return (7 if v < 6 else 6) if fl else falz(B, u / 8, v / 8, a, 1)
    if a == DECK_Z: return 11
    return ziegel(A, u, v, a, 2, 1) if fl else 4
def deckung(p, q, seite, r): return falz(B, p, q, 0, 1)
def nachbar(a, fl, u, v):
    seite = fl != OBEN
    if a in (PUTZ2, P_FU):                                      # Auto: zwei Blöcke, Räder unten, Scheiben oben, der Rest des Würfels bleibt Schatten
        if not seite: return 8 if 1 <= v <= 6 else 7
        if v < 1: return 7
        if v < 3: return 14 if u in (0, 7) else 9
        if v > 5: return 14 if u in (1, 2, 5, 6) else 6 if v == 6 else 14
        return 15 if v == 4 and u == (0 if a == PUTZ2 else 7) else 7 if v < 5 else 6
    if a == P_SIMS:                                             # Tankwagen: Kessel über Rädern, rotes Band
        if not seite: return 5 if v < 4 else 4
        if v > 5: return 14 if u in (1, 2, 5, 6) else 10
        return 11 if v in (3, 4) else 5 if v < 3 else 3
    if a == P_FO and seite: return 5 if v in (0, 7) or u in (0, 7) else 2 if u in (1, 6) else 14 if (u + v) % 5 else 9
    if a == P_DACH: return (12 if u % 4 < 2 else 11) if not seite else 13 if v < 2 else 11
    return t(N_WAND, 3 + (rnd(u, v, a) > 226) - (rnd(u, v, a) < 14) - (seite and v == 7))
def boden(x, d):
    if d in (13, 14, 15): return ('strich', (1, 0)) if d == 15 and x % 4 < 2 else ('asphalt', 0)
    if d == 12: return 'rinne', (0, -1)
    if d == 0: return 'gleis', (1, 0)
    if 1 <= x <= 10 and 1 <= d <= 11: return 'platte', 0
    if x in (11, 12, 13, 14) and 1 <= d <= 11: return 'gehweg', (x + d) & 1
    return 'kies' if d < 0 else 'pflaster', 0
HAEUSER = ((-9, 3, 6, 5, 4, 0), (-8, -4, 5, 5, 6, 1), (-1, -9, 6, 4, 5, 0), (7, -8, 5, 4, 7, 1), (14, -7, 5, 4, 4, 0), (20, -2, 4, 5, 5, 1))
def fern_haus(was, art, u, v, fl):
    s = was[1]
    if was[0] == 'dach': return 5 if fl == OBEN else 6
    return (15 if s & 5 == 5 else 14) if 2 <= u <= 5 and 1 <= v <= 5 else (8 if s & 1 else 9) if fl == LINKS else 7
DUNST = 0
def fernbild():
    z = {}; stadt(z, ((3, 80, 26), (2, 84, 18)), 21, (0, 0), (16, 20, 24))
    for x, h in ((40, 44), (92, 52), (150, 38), (214, 48)): rechteck(z, x, x + 3, 82 - h, 104, 12); rechteck(z, x, x + 3, 84 - h, 86 - h, 13)      # Schlote
    return z
SPERRE = 0; REQ_BODEN = {'pflaster', 'kies'}; REQ_ZAHL = 3
REQ_ORTE = ((2, 120), (226, 122), (10, 158), (218, 168), (196, 176), (30, 176))
def requisit(x, y):                                             # Fässer
    for cx, cy in ((11, 20), (20, 22), (15, 13)):
        X, Y = x - cx, y - cy
        if -4 <= X <= 4 and -5 <= Y <= 6: return 15 if Y == -5 and abs(X) < 4 else 14 if Y == -4 else 13 if X < -1 else 12 if X < 3 or Y in (-1, 3) else 10
    return 0
