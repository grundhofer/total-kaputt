"""Level 13 Hängedach: Kino der Fünfziger, rosa Putz, türkise Kacheln, leuchtendes Vordach. Blaue Stunde. WAND2 ist für die Stützen frei."""
from stil.basis import *
FARBE_A = [(92,44,84), (142,72,110), (194,110,136), (232,158,166), (255,212,200)]
FARBE_B = [(20,76,96), (32,118,132), (74,170,172), (164,224,210)]
FARBE_C = [(74,72,104), (116,112,142), (172,164,184), (236,224,222)]
DUNKEL, HELL = (22,18,48), (255,226,130)
LEUCHTET = 1; SCHATTEN = ((.54, .50, .72), (6, 4, 30)); MAUER = ST_PUTZ
SAND = [(70,58,86), (104,86,108), (148,122,130), (188,160,152), (222,200,180)]
GRUEN = [(150,104,20), (206,152,28), (246,204,64), (255,240,150)]    # Lichterkette
RUF = [(96,30,62), (150,44,76), (206,70,90), (250,130,120)]
FERN = [(48,44,104), (60,56,120), (76,70,136), (98,88,150), (44,40,92), (40,46,88), (52,60,104), (66,78,120), (84,98,136),
        (70,62,126), (92,78,142), (120,96,154), (150,118,162), (28,24,66), (255,220,130)]
HIMMEL = ((0, (18, 22, 74)), (24, (42, 44, 118)), (44, (96, 74, 150)), (62, (188, 112, 156)), (78, (250, 170, 150)), (208, (250, 180, 150)))
STAUBTON = (.98, .92, 1.0); STAUB = .92
BAND_ROT = {1: 3, 7: 12, 4: 2}
ROLLEN = {WAND2: (ST_LATTE, S_STEIN), WAND3: (ST_FARBE_B, S_MAUER), SIMS: (ST_STEIN, S_STEIN), F_OR: (ST_FENSTER, S_STEIN), HOLZ: (ST_PUTZ, S_MAUER), DACH: (ST_STEIN, S_STEIN), DECK_Z: (ST_STEIN, S_STEIN)}
OBEN_WIE = {F_OL: WAND, F_OR: WAND, WAND3: WAND}; PAARE = {}
def zelle(k):
    if k.s == 3: return SIMS                                    # das Vordach und seine Einspannung
    if k.y == 7: return DACH
    if k.y < 3: return F_OR if k.seite and k.seite[1] and k.i in (1, 2) and k.y < 2 else WAND3      # Schaukästen
    if k.seite and k.y in (4, 5) and 0 < k.i < k.l - 1 and k.i & 1: return F_OL
    return WAND
def dach(h):
    h.kante(0, 3, 1, 7, 8)
    for z in (3, 4, 5): h.setz(3, 9, z, DECK_Z)                 # Leuchtschrift auf dem Dach
def tex(a, fl, u, v, drin):
    if a == WAND2:                                              # Stahlstütze: Rohr mit Fußplatte, gelb und schwarz
        if not fl: return 12 if 2 <= u <= 5 and 2 <= v <= 5 else 10
        if v == 7: return 11
        return (15 if (u + v) % 6 < 3 else 14) if 2 <= u <= 5 else 10 if u in (1, 6) else 14
    if a == SIMS:
        if not fl: return 13 if (u + v) % 4 else 12
        return 13 if v < 2 else (15 if u % 2 else 12) if v < 4 else 7 if v < 7 else 6      # Lichterkante
    if a == WAND3: return (9 if v == 0 and u % 4 == 0 else 6 if u % 4 == 3 or v % 4 == 3 else 7 + (rnd(u // 4, v // 4, a) > 150)) if fl else 9
    if a == F_OR and fl: return fenster(13, 15, 7, u, v, 0, 0, 7, 0, 5)
    if a == F_OL and fl: return 13 if v == 7 else fenster(5, 15, 3, u, v, 1, 0, 6, 1, 4)
    if a == DACH: return (12 if v < 2 else 11) if fl else 11 + (rnd(u, v, 3) > 200)
    if a == DECK_Z: return (15 if (u // 2 + v // 2) % 2 else 4) if fl and v < 6 else 10 if fl else 13
    return putz(A, u, v, a, 2) if fl else 5
def boden(x, d):
    if d in (13, 14, 15): return 'asphalt' if d != 14 or x % 4 > 1 else 'strich', 0 if d != 14 or x % 4 > 1 else (1, 0)
    if d == 12: return 'rinne', (0, -1)
    if 4 <= x <= 10 and 2 <= d <= 9: return 'platte', 0
    if x >= 13 or x < -4: return 'pflaster', 0
    return 'gehweg', (x + d) & 1
HAEUSER = ((-8, 5, 5, 4, 5, 0), (-7, -2, 4, 5, 7, 1), (-2, -8, 4, 4, 7, 1), (4, -7, 4, 3, 5, 0), (9, -6, 4, 4, 8, 1), (14, -7, 4, 4, 6, 0), (19, -3, 4, 4, 7, 1))
def fern_haus(was, art, u, v, fl):
    s = was[1]
    if was[0] == 'dach': return 5 if fl == OBEN else 14
    return (15 if s & 5 == 5 else 14) if 2 <= u <= 5 and 1 <= v <= 5 else (7 if s & 1 else 8) if fl == LINKS else 6
DUNST = 0
def fernbild(): z = {}; stadt(z, ((12, 78, 40), (11, 82, 28), (10, 84, 18)), 13, (.12, .22, .3), (8, 12, 16, 20)); return z
SPERRE = 0; REQ_BODEN = {'pflaster', 'gehweg'}; REQ_ZAHL = 3
REQ_ORTE = ((14, 152), (208, 150), (226, 124), (100, 172), (176, 164), (60, 170), (2, 120))
BAUM = [(30,24,60), (46,38,86), (70,60,112), (104,92,146), (150,136,176), (214,196,214), (255,226,130), (255,246,200), (206,150,70), (22,18,48), (44,60,96), (150,40,48), (208,72,56), (250,150,90), (190,214,232)]
def requisit(x, y):                                             # Laterne mit zwei Kugeln
    if 15 <= x <= 16 and 8 <= y < 31: return 3 if x == 15 else 1
    if y == 8 and 9 <= x <= 22: return 2
    if 13 <= x <= 18 and y == 31: return 2
    for cx in (9, 22):
        r = (x - cx) ** 2 + (y - 5) ** 2
        if r < 10: return 8 if r < 4 else 7
    return 0
