"""Vorgaben und Werkzeug fuer die Stile. Ein Stil ist ein Modul mit Namen wie hier; was es nicht festlegt, kommt von hier.

Farben: Palette 1 hat drei Verlaeufe A (1-5), B (6-9), C (10-13), dazu 14 dunkel und 15 hell. Jeder Stil fuellt sie neu, die Nummern bleiben:
deshalb passen Schutt, Splitter und das grosse Stueck ohne eigene Bilder zum Haus. Palette 7 gehoert Boden und Nachbar: 1-5 Sandbett, 6-9 und 10-13 frei."""
import math, random
from welt import rnd, misch, OBEN, LINKS, RECHTS
from arten import *
A, B, C = (1, 2, 3, 4, 5), (6, 7, 8, 9), (10, 11, 12, 13)
P7S, P7G, P7R = A, B, C                                         # dieselben Plaetze in Palette 7: Sand, Gruen (oder Wasser), Ruf-Farbe
def t(r, l): return r[max(0, min(len(r) - 1, int(l)))]

# ---------------------------------------------------------------- Vorgaben
FARBE_A = [(92,36,32), (140,56,42), (186,80,52), (222,116,70), (250,168,108)]
FARBE_B = [(84,50,30), (132,84,44), (182,124,66), (228,178,108)]
FARBE_C = [(84,82,96), (132,130,140), (186,180,176), (230,222,204)]
DUNKEL, HELL = (30,24,40), (255,246,214)
SCHATTEN = ((.46, .44, .62), (8, 6, 26))
RAUM_UNTEN = [(36,70,74), (56,104,100), (88,142,126), (136,186,156), (206,230,196)]
RAUM_OBEN = [(98,52,62), (146,84,78), (192,124,94), (232,172,122), (255,214,160)]
SAND = [(84,68,84), (128,104,96), (182,150,104), (224,194,130), (250,228,168)]
GRUEN = [(34,62,48), (56,96,52), (92,138,58), (142,180,80)]
RUF = [(92,40,52), (150,58,56), (206,92,70), (240,140,96)]
FERN = [(70,66,116), (88,80,130), (110,96,144), (138,114,158), (172,138,168), (58,72,104), (70,90,112), (88,112,120), (118,138,132),
        (112,92,150), (140,108,158), (176,128,162), (208,152,164), (52,48,92), (255,214,130)]
HIMMEL = ((0, (30, 40, 108)), (20, (72, 72, 152)), (38, (170, 104, 160)), (54, (244, 144, 126)), (74, (255, 206, 142)), (208, (255, 214, 150)))
STAUB = 1.0                                                     # Helligkeit der Staubwolke
STAUBTON = (1, 1, 1)
DACH_HELL = 0                                                   # rechte Dachflaeche: 0 eine Stufe dunkler, 1 Schattenpalette
LICHT = ((1, 1, 1), (0, 0, 0))                                  # faerbt alles ausser dem Himmel: Tageszeit
LEUCHTET = 0                                                    # 1: Farbe 15 bleibt auch im Schatten hell (erleuchtete Fenster)
DUNST = 1                                                       # ferner Boden in den Dunstfarben der Palette 4
BAND_ROT = {1: 3, 7: 11, 4: 2}                                  # Farbe des Absperrbands je Palette; dazu Weiss
GLAS = {14, 11, 15}                                             # Farben in Fenstern, die beim Springen der Scheibe wechseln
MAUER = ST_ZIEGEL                                               # Blockbild der Waende beim Kippen
ROLLEN = {}                                                     # Zellart -> (Blockbild, Schuttbild), wo die Vorgabe aus rollen() nicht passt
GEWICHT = {}                                                    # Zellart -> 0 Mauer 16, 1 Beton 20, 2 Holz 4, 3 Glas 2 Sechzehntel, wo die Vorgabe nicht passt
INNENWAND = {WAND, WAND2, WAND3, F_OL, F_OR, F_UL, F_UR, BETON, HOLZ, HOLZ2, SIMS}      # Innenseite zeigt Tapete statt Stoff
OBEN_WIE = {F_OL: WAND, F_OR: WAND, F_UL: WAND, F_UR: WAND, WAND2: WAND, WAND3: WAND}
PAARE = {F_OL: F_OR, F_OR: F_OL, F_UL: F_UR, F_UR: F_UL}         # Zellbilder, die nebeneinander ein Ganzes ergeben: linke und rechte Haelfte (von aussen gesehen: k.i waechst nach rechts)
def tapete(u, v, raum):
    """Innenseite der Waende, Farbnummer (Palette 5 unten, 6 oben): Streifen und Fussleiste"""
    if v == 7: return 7
    return 13 if u % 4 == 1 and v % 4 == 1 else 12 if u % 4 in (1, 2) else 11
HAEUSER = ()                                                    # ferne Haeuser (x, d, breit, tief, hoch, stil)
GRENZE = 1

# ---------------------------------------------------------------- Stoffe. Rueckgabe Farbnummer
def ziegel(r, u, v, var=0, basis=2, fein=0):
    """Laeuferverband, zwei Lagen je Block; fein: vier Lagen"""
    if fein:
        lage = v // 2; q = (u + (2 if lage & 1 else 0)) % 4
        if v & 1: return t(r, basis - 1)
        return t(r, basis - 1 if q == 3 else basis + (rnd(var, lage, u // 4, 3) > 170))
    lage = v // 4; q = (u + (4 if lage else 0)) % 8
    if v % 4 == 3 or q == 7: return t(r, basis - 1)
    s = rnd(var, lage, (u + (4 if lage else 0)) // 8, 77); c = basis + (1 if s > 170 else -1 if s < 40 else 0)
    return t(r, c + (v % 4 == 0 and q < 6))
def quader(r, u, v, var=0, basis=1):
    """grosse Werksteine: je Block einer, jede zweite Art geteilt"""
    q = (u + (4 if var & 1 else 0)) % 8; s = rnd(var, u // 2, v // 2, 5)
    if v == 7 or q == 7: return t(r, basis - 1)
    if v == 0 or q == 0: return t(r, basis + 2)
    return t(r, basis + (s > 190) - (s < 26) + (1 if v < 3 else 0))
def putz(r, u, v, var=0, basis=2):
    s = rnd(u, v, var, 9); return t(r, basis + (s < 12) - (s > 232))
def bretter(r, u, v, var=0, basis=2, senk=0):
    """Bretter, 4 Punkte breit"""
    if senk: u, v = v, u
    s = rnd(u // 3, v // 4, var, 21)
    if v % 4 == 3: return t(r, basis - 1)
    return t(r, basis + (v % 4 == 0) - (s > 205) + ((v // 4 + var) & 1 and s < 90))
def welle(r, u, v, var=0, basis=1):
    """Wellblech, senkrecht"""
    c = (2, 1, 0, 1)[u % 4]; s = rnd(u // 2, v, var, 4)
    return t(r, basis + c - (s > 244) - (v == 7))
def beton(r, u, v, var=0, basis=2):
    s = rnd(u, v, var, 33); return t(r, basis + (s < 26) - (s > 225))
def fenster(rahmen, glas, wand, u, v, rand=1, oben=1, unten=6, mitte=1, blink=15, var=0):
    """ein Fenster in einem Block. rahmen, glas: Farbnummern"""
    a, b = rand, 7 - rand
    if not (a <= u <= b and oben <= v <= unten): return wand
    if u in (a, b) or v in (oben, unten) or (mitte and v == (oben + unten) // 2) : return rahmen
    return blink if (u + v + var) % 7 == 1 else glas
def grosses_fenster(a, u, v, rahmen, glas, wand, blink=11, tief=12):
    """Fenster ueber 2 x 2 Bloecke, wie bisher: F_OL, F_OR oben, F_UL, F_UR unten"""
    q = u if a in (F_OL, F_UL) else 7 - u; o = a in (F_OL, F_OR)
    if q == 0: return wand
    if q == 1: return rahmen
    if o and v < 2: return rahmen if v else tief
    if not o and v == 7: return rahmen
    if (not o and v == 6) or q == 7 or (o and v == 7): return tief
    s = (u + v + (8 if a in (F_OR, F_UR) else 0) + (0 if o else 8)) % 16
    return blink if s in (3, 4, 9) else glas

# ---------------------------------------------------------------- Dachdeckung. p laeuft an der Traufe entlang, q die Schraege hinunter, je Block 0..1
def pfannen(r, p, q, var=0, basis=1, reihen=2):
    k = int(q * reihen); f = q * reihen - k; h = (p * 2) % 1
    if f > .82: return t(r, basis - 1)
    return t(r, basis + (1 if h < .55 else 0) + (f < .22) * (h < .55))
def schiefer(r, p, q, var=0, basis=1, reihen=3):
    k = int(q * reihen); f = q * reihen - k; h = p * 2 + .5 * (k & 1); s = rnd(int(h) & 1, k, var, 8)
    if f > .72 : return t(r, basis - 1)
    if h % 1 < .14: return t(r, basis - 1)
    return t(r, basis + (s > 150) + (f < .3 and s > 60))
def stroh(r, p, q, var=0, basis=2):
    s = rnd(int(p * 8) & 7, int(q * 3), var, 6)
    if q > .9: return t(r, basis - 2)
    if .42 < q < .5: return t(r, basis - 1)
    return t(r, basis + (s > 178) - (s < 70))
def falz(r, p, q, var=0, basis=1):
    """Blech mit stehenden Falzen"""
    h = (p * 2) % 1; s = rnd(int(p * 8) & 7, int(q * 4), var, 12)
    return t(r, basis + 2 if h < .24 else basis - 1 if h < .4 else basis + (s > 236) - (q > .92))

# ---------------------------------------------------------------- Boden. -> (Farbnummer, Palette)
def b_asphalt(u, v, x, d, r): return 10 + (r < 28), 1
def b_strich(u, v, x, d, r, var): return (13 if 2 < (v if var[0] else u) < 5 else 10 + (r < 28)), 1
def b_rinne(u, v, x, d, r, var):
    q = v if var[1] else u; q = 7 - q if var[0] + var[1] > 0 else q
    return (12 if q == 0 else 14 if q == 1 else 10 + (r < 28)), 1
def b_gehweg(u, v, x, d, r): return (11 if u == 7 or v == 7 else 13 if r < 24 else 12), 1
def b_platte(u, v, x, d, r):
    if (u == 7 and x & 1 == 0) or (v == 7 and d & 1 == 0): return 10, 1
    q = rnd(x * 2 + u // 4, d * 2 + v // 4, 7); return (10 if q < 26 and r < 150 else 12 if r < 34 else 11), 1
def b_pflaster(u, v, x, d, r):
    """Kopfsteine 4 x 4, jede zweite Reihe versetzt"""
    a = (u + (2 if v // 4 else 0)) % 4
    if v % 4 == 3 or a == 3: return 10, 1
    return 11 + (rnd((u + (2 if v // 4 else 0)) // 4, v // 4, (x + 2 * d) & 3, 13) > 150) - (r > 246), 1
def b_wiese(u, v, x, d, r, var):
    q = rnd(u // 2 + (x & 1) * 4, v // 2 + (d & 1) * 4, var); c = 8 if q > 70 else 7
    if r < 7: c = 9
    if var == 2 and r > 253: c = 5
    return c, 7
def b_bretter(u, v, x, d, r, laengs):
    a = v if laengs else u; b = u if laengs else v
    if a % 4 == 3: return 6, 1
    return 8 - (r > 226) + (a % 4 == 0) - (b == (7 if a > 3 else 3)), 1
def b_strand(u, v, x, d, r): return (4 if r > 60 else 5) - (r > 246), 7
def wasser(rampe, pal, u, v, x, d):
    """ruhige Wellen: kurze helle Striche, versetzt"""
    a = (u + 8 * (x & 1)) ; b = (v + 8 * (d & 1)); s = (a - b) % 16; q = (a + b) % 8
    if q == 1 and s in (2, 3, 4): return rampe[3], pal
    if q == 5 and s in (10, 11, 12, 13): return rampe[2], pal
    if q in (2, 6) and s % 8 in (3, 4): return rampe[0], pal
    return rampe[1], pal
def b_kies(u, v, x, d, r): return 11 + (r < 70) - (r > 200) + (r < 9), 1
def b_gleis(u, v, x, d, r, laengs):
    """eine Schiene in der Mitte des Felds, Schwellen quer"""
    a = v if laengs else u; b = u if laengs else v
    if a == 3: return 13, 1
    if a == 4: return 14, 1
    if b % 4 < 2: return 6 + (r < 90), 1
    return b_kies(u, v, x, d, r)
def b_sand(u, v, x, d, r, var):
    if any(var >> i & 1 and q == 0 for i, q in enumerate((u, v, 7 - u, 7 - v))): return 2, 7
    h = rnd(u, v, 9); return (5 if h < 34 else 3 if h < 70 or (u + 2 * v) % 8 == 0 else 4), 7
def bodenbild(b, var, u, v, x, d):
    r = rnd(u + (x & 1) * 8, v + (d & 1) * 8, 5)
    if b == 'sand': return b_sand(u, v, x, d, r, var)
    f = {'asphalt': b_asphalt, 'gehweg': b_gehweg, 'platte': b_platte, 'pflaster': b_pflaster, 'strand': b_strand, 'kies': b_kies}.get(b)
    if f: return f(u, v, x, d, r)
    f = {'strich': b_strich, 'rinne': b_rinne, 'wiese': b_wiese, 'bretter': b_bretter, 'gleis': b_gleis}[b]
    return f(u, v, x, d, r, var)
RICHTUNG = {'strich', 'rinne', 'bretter', 'gleis', 'ufer', 'mauer', 'steg'}      # var ist (dx, dd) und dreht sich mit dem Blick
def kreuzung(x, d, grund='wiese'):
    """Boden der bisherigen Fassung: Strasse vorn und rechts, Gehweg, Platte unter dem Haus"""
    if 12 <= d <= 16 or 18 <= x <= 22:
        if 12 <= d <= 16 and 18 <= x <= 22: return 'asphalt', 0
        if d == 14 and x % 4 < 2: return 'strich', (1, 0)
        if x == 20 and d % 4 < 2: return 'strich', (0, 1)
        if d == 12 or x == 18: return 'rinne', (0, -1) if d == 12 else (-1, 0)
        return 'asphalt', rnd(x, d) & 1
    if d in (11, 17) or x in (17, 23): return 'gehweg', (x + d) & 1
    if x == 11 or (x == 12 and d > 5): return 'gehweg', (x + d) & 1
    if 1 <= x <= 10 and 1 <= d <= 10: return 'platte', 0
    if x < 1 and d in (-4, -5): return 'asphalt', 0
    if x in (-3, -4) and -3 <= d <= 10 or d in (-3, -2) and -4 <= x <= 16: return 'gehweg', (x + d) & 1
    return grund, rnd(x, d, 3) % 3
boden = kreuzung

# ---------------------------------------------------------------- Ferne: Bildpunkte in Palette 4, {(X, Y): Farbe}. Y ab 0, der Boden beginnt um Zeile 76
def huegel(z, hoehe, amp, farbe, saat, bis=104, wald=0):
    w = random.Random(saat); f = [(w.uniform(.6, 1), w.choice((1, 2, 3, 4)), w.uniform(0, 6.3)) for _ in range(3)]; s = sum(g[0] / g[1] for g in f)
    for X in range(256):
        y = hoehe - int(amp * (sum(g / k * math.sin(X * k * math.pi / 128 + o) for g, k, o in f) / s + 1) / 2 + .5)
        if wald: y -= (0, 1, 3, 1, 0, 2, 1, 0)[X % 8]
        for Y in range(max(0, y), bis): z[X, Y] = farbe
def rechteck(z, x0, x1, y0, y1, farbe):
    for X in range(max(0, x0), min(256, x1 + 1)):
        for Y in range(max(0, y0), y1 + 1): z[X, Y] = farbe
def meer(z, y0, tief, mittel, hell, bis=104):
    """Wasser bis zum Horizont, alle 32 Punkte gleich: braucht wenige Kacheln"""
    for Y in range(y0, bis):
        for X in range(256):
            a = X % 32; s = Y - y0; z[X, Y] = hell if s == 0 else hell if s > 3 and (s * 5 + a) % 32 in (3, 4, 5) and s % 4 == 1 else mittel if s < 5 or (s * 11 + a) % 16 < 5 else tief
def stadt(z, schichten=((13, 78, 46), (12, 80, 34), (11, 82, 22)), saat=11, licht=(.10, .22, .34), breit=(8, 12, 16, 16, 20)):
    w = random.Random(saat)
    for i, (farbe, grund, hoch) in enumerate(schichten):
        x = -4
        while x < 256:
            b = w.choice(breit); h = int(hoch * (.35 + .65 * w.random()))
            for X in range(max(0, x), min(256, x + b)):
                sp = 5 if i < 2 and h > hoch * .8 and X - x == b // 2 else 0
                for Y in range(grund - h - sp, 104): z[X, Y] = 15 if Y > grund - h + 2 and (X - x) % 4 == 1 and Y % 5 == 2 and w.random() < licht[i] else farbe
            x += b + w.choice((0, 0, 2, 4))
def fernbild(): z = {}; stadt(z); return z
def fern_haus(was, art, u, v, fl):
    """Farbe (Palette 4) eines fernen Hauses; was: ('dach' | 'wand' | 'keil', stil + Fensterlage)"""
    s = was[1]
    if was[0] != 'wand': return (5 if s & 1 else 4) if fl == OBEN else 4 if fl == LINKS else 2
    b = (4 if s & 1 else 3) - (2 if fl == RECHTS else 0)
    return 14 if 2 <= u <= 5 and 1 <= v <= 5 else max(1, b)

# ---------------------------------------------------------------- Nachbarhaus (Palette 7) und Kleid
N_WAND, N_DACH, N_RAHMEN = P7S, P7R, (7, 8)
def nachbar(a, fl, u, v):
    seite = fl != OBEN
    if a in (PUTZ, PUTZ2): s = rnd(u, v, a); return t(N_WAND, 3 - (s > 222) + (s < 14) - (seite and v == 7))
    if a in (P_FO, P_FU):
        if not seite or u in (0, 7): return N_WAND[3]
        if u in (1, 6): return N_RAHMEN[v % 2]
        if a == P_FU and v > 5: return N_WAND[4] if v == 6 else N_WAND[2]
        if a == P_FO and v < 2: return N_WAND[4] if v else N_WAND[3]
        return 14 if (u + v) % 5 else N_WAND[0]
    if a == P_DACH:
        if fl == OBEN: return N_DACH[(2 if u % 4 < 2 else 1) if v % 4 != 3 else 0]
        return N_DACH[3] if v < 2 else N_DACH[1] if u % 2 else N_DACH[2] if v < 5 else N_DACH[0]
    return N_WAND[4] if v < 3 and seite else N_WAND[3]           # P_SIMS

def wandart(k):
    """Aussenmauer aus Stein: Vorgabe Wand mit grossen Fenstern. k siehe tafeln.Kleid"""
    return (WAND, WAND, WAND2, WAND3)[rnd(k.x, 9 - k.z, k.y) & 3]
def zelle(k): return {1: WAND, 2: HOLZ if (k.x + k.y + k.z) & 1 else HOLZ2, 3: BETON, 4: F_OL}[k.s]
def dach(k): pass
def tex(a, fl, u, v, drin): return 11
def deckung(p, q, seite, a): return pfannen(B, p, q)
# ---------------------------------------------------------------- Requisiten: ein Bild 32 x 32 (Palette 5/6 der Sprites), Orte je Blick
BAUM = [(24,36,44), (32,62,48), (52,92,50), (84,130,54), (132,172,70), (184,206,100), (60,38,34), (96,62,42), (140,92,56), (28,24,40), (44,60,96), (150,40,48), (208,72,56), (250,150,90), (190,214,232)]
def busch(x, y, sa=0):
    if 13 <= x <= 17 and y >= 21: return 7 if x < 14 or x > 16 else 9 if x == 14 else 8
    b = bl = 0
    for cx, cy, r in ((16, 9, 8.6), (9, 13, 7), (23, 13, 7.2), (13, 18, 6.6), (20, 18, 6.4), (16, 14, 8)):
        q = ((x - cx) ** 2 + ((y - cy) * 1.15) ** 2) / (r * r)
        if q < 1:
            l = 1 - q * .3 + ((cx - x) * .5 + (cy - y) * .8) / r
            if l > bl or b == 0: bl, b = l, 1
    if not b: return 0
    l = bl + (rnd(x // 2, y // 2, sa) - 128) / 420 - (y - 12) * .02
    return 6 if l > 1.62 else 5 if l > 1.28 else 4 if l > .95 else 3 if l > .62 else 2 if l > .3 else 1
requisit = busch
def sperre(x, y):
    X = x - 16
    for h in (15, 21):
        q = y - h - X // 2
        if -13 <= X <= 12 and 0 <= q < 4: return 10 if q == 3 else 13 if (X + q + 40) // 4 % 2 else 15
    for bx in (-11, 9):
        q = y - 13 - (X // 2)
        if X in (bx, bx + 1) and 0 <= q < 15: return 9 if X == bx else 7
    return 0
SPERRE = 1                                                      # Absperrung auf der Strasse vorn (nur Blick 0)
REQ_BODEN = {'wiese'}; REQ_ZAHL = 4
REQ_ORTE = ((6, 118), (20, 172), (216, 172), (150, 176), (224, 124), (92, 178), (186, 150), (2, 150), (120, 168), (60, 160))
