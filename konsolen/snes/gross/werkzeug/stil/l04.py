"""Level 4 Stadthaus auf Stelzen: mint, viele Fenster, Schieferdach. Enge Gasse im Regen."""
from stil.basis import *
FARBE_A = [(38,74,74), (62,112,106), (100,154,140), (146,194,172), (202,232,210)]
FARBE_B = [(36,40,58), (58,66,88), (88,100,124), (134,148,168)]
FARBE_C = [(64,68,82), (98,104,116), (140,146,152), (196,202,200)]
DUNKEL, HELL = (24,28,44), (255,226,150)
LEUCHTET = 1; SCHATTEN = ((.60, .62, .74), (2, 4, 14)); MAUER = ST_PUTZ
SAND = [(76,64,72), (110,88,88), (148,118,106), (184,152,128), (214,188,160)]
GRUEN = [(36,56,58), (54,80,74), (80,108,92), (118,144,118)]
RUF = [(70,42,50), (102,58,60), (140,82,74), (178,118,100)]
FERN = [(74,86,106), (90,102,122), (108,120,138), (128,140,154), (64,74,94), (86,92,108), (104,108,120), (70,88,96), (88,108,112),
        (96,108,128), (100,112,130), (116,128,144), (132,144,158), (44,52,70), (255,214,130)]
HIMMEL = ((0, (68, 80, 104)), (30, (100, 114, 136)), (56, (140, 152, 166)), (76, (170, 180, 188)), (208, (170, 180, 188)))
STAUBTON = (.90, .93, .98); STAUB = .94
ROLLEN = {WAND3: (ST_STEIN, S_STEIN), HOLZ: (ST_STEIN, S_STEIN), WAND2: (ST_FENSTER, S_MAUER)}
OBEN_WIE = {WAND2: WAND, F_OL: WAND}
PAARE = {}
def zelle(k):
    if k.y < 3: return WAND3
    if k.y == 3: return HOLZ
    if k.y == 7: return DACH
    if not k.seite or k.i in (0, k.l - 1) or k.y == 5: return WAND if not (k.y == 5 and k.seite and k.i not in (0, k.l - 1)) else F_UR
    return F_OL if (k.i + k.y) % 3 == 0 else WAND2                # dunkle und erleuchtete Fenster
def dach(h): h.walm(3, 9, 1, 6, 7); h.walm(4, 8, 2, 5, 8); h.walm(5, 7, 3, 4, 9)
def tex(a, fl, u, v, drin):
    if a == WAND3: return quader(C, u, v, a, 1) if fl else 12
    if a == HOLZ: return (13 if v < 2 else 12 if v < 5 else 11 if u % 4 else 10) if fl else 11
    if a == DACH: return schiefer(B, u / 8, v / 8)
    if a in (WAND2, F_OL) and fl: return 13 if v == 7 else fenster(13, 15 if a == F_OL else 14, 3, u, v, 1, 0, 6, 1, 4 if a == F_OL else 11)
    if a == F_UR and fl: return 5 if v in (3, 4) else 4 if v == 2 or v == 5 and u % 2 else 3      # Gesims zwischen den Geschossen
    return putz(A, u, v, a, 2) if fl else 4
def deckung(p, q, seite, r): return schiefer(B, p, q)
def boden(x, d):
    if d in (12, 13, 14): return 'pflaster' if d != 13 else 'rinne', 0 if d != 13 else (0, 1)
    if x == 12 or d in (11, 15): return 'gehweg', 0
    if x in (0, -1): return 'pflaster', 0
    if 1 <= x <= 11 and 1 <= d <= 10: return 'platte', 0
    return 'pflaster', 0
HAEUSER = ((-8, 7, 5, 4, 6, 0), (-7, 0, 4, 5, 7, 1), (-9, 13, 5, 4, 5, 1), (-3, -8, 4, 4, 8, 1), (3, -6, 4, 3, 7, 0), (8, -6, 4, 4, 8, 1), (13, -7, 4, 4, 7, 0), (18, -5, 4, 4, 6, 1), (20, 1, 4, 4, 6, 0))
def fern_haus(was, art, u, v, fl):
    s = was[1]
    if was[0] == 'dach': return 5 if fl == OBEN else 14
    w = (7 if s & 1 else 9) if fl == LINKS else (6 if s & 1 else 8)
    return (15 if s & 6 == 6 and fl == LINKS else 14) if 2 <= u <= 5 and 1 <= v <= 5 else w
DUNST = 0
def fernbild(): z = {}; stadt(z, ((12, 78, 44), (11, 82, 30)), 5, (.05, .10), (12, 16, 20)); return z
REQ_BODEN = {'pflaster', 'gehweg'}; REQ_ZAHL = 3; SPERRE = 0
REQ_ORTE = ((14, 156), (196, 164), (100, 176), (226, 128), (60, 170))
BAUM = [(30,36,50), (48,56,72), (74,84,100), (110,120,132), (156,164,170), (214,214,196), (255,226,150), (255,246,210), (200,160,96), (24,24,40), (44,60,96), (150,40,48), (208,72,56), (250,150,90), (190,214,232)]
def requisit(x, y):                                             # Strassenlaterne
    if 15 <= x <= 16 and 9 <= y < 30: return 3 if x == 15 else 1
    if 13 <= x <= 18 and y == 30 or 14 <= x <= 17 and y == 29: return 2
    if 12 <= x <= 19 and y == 2 or 13 <= x <= 18 and y == 1: return 2
    if 13 <= x <= 18 and 3 <= y < 9 - (abs(x - 15.5) > 2): return 8 if 14 <= x <= 17 and y < 8 else 7
    return 0
