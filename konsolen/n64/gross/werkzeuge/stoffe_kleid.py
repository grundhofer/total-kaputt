"""Texturen fuer die Kleider der Level (kleid.c). Wird von stoffe.py eingebunden, Aufruf dort.
Grundlage: erweiterung/gebaeude/bild/texturen.py, dazu Schilder, leuchtende Fenster und einige Fassaden. Nur Standardbibliothek, fester Zufall, keine fremden Bilder.
Jede Textur ist 32x32 Punkte fuer 2x2 Bloecke und kachelbar. NEU: Name -> Funktion(x, y) -> (r, g, b). OHNE_RISSE: Boden und Schilder"""
import math, random
N = 32
def mal(c, h): return tuple(v * h for v in c)
def misch(a, b, t): return tuple(p * (1 - t) + q * t for p, q in zip(a, b))
def rauschen(saat, f):
    z = random.Random(saat); g = [[z.uniform(-1, 1) for _ in range(f)] for _ in range(f)]
    def r(x, y):
        x = x / N * f; y = y / N * f; x0, y0 = math.floor(x), math.floor(y); a, b = x - x0, y - y0; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b)
        h = lambda i, j: g[j % f][i % f]
        return (h(x0, y0) * (1 - a) + h(x0 + 1, y0) * a) * (1 - b) + (h(x0, y0 + 1) * (1 - a) + h(x0 + 1, y0 + 1) * a) * b
    return r
n1, n2, n3 = rauschen(1, 4), rauschen(2, 16), rauschen(3, 8)
def zz(*a):
    h = 7
    for v in a: h = (h * 1000003 ^ int(v) * 8191) & 0xffffffff
    return random.Random(h).random()

def mauer(steine, fuge, reihe=5.34, breit=10.67, licht=.14, streu=1):
    """Laeuferverband: steine = Farben, aus denen je Stein gewaehlt wird"""
    zeilen = round(N / reihe); spalten = round(N / breit)
    def f(x, y):
        r = int(y * zeilen / N); q = y * zeilen / N - r; xx = (x + (N / spalten / 2 if r & 1 else 0)) % N; s = int(xx * spalten / N); p = xx * spalten / N - s
        if q < 1 / (N / zeilen) or p < 1 / (N / spalten): return mal(fuge, .94 + .06 * n2(x, y))
        t = zz(r, s, 5); c = steine[int(zz(r, s, 9) * len(steine))]
        return mal(c, .93 + .14 * t * streu + .07 * n2(x, y) + (licht if q < 2.05 / (N / zeilen) else 0) - (licht if q > 1 - 1.05 / (N / zeilen) else 0))
    return f
def quader(c, fuge, hoch=16, breit=16):
    """Grosse Natursteine mit Fase"""
    def f(x, y):
        r = y // hoch; xx = (x + (breit // 2 if r & 1 else 0)) % N; s = xx // breit; p, q = xx % breit, y % hoch
        if p == 0 or q == hoch - 1: return fuge
        h = .9 + .16 * zz(r, s, 3) + .10 * n1(x * 2, y * 2) + .06 * n2(x, y)
        if q == 0 or p == 1: h += .13
        if q == hoch - 2 or p == breit - 1: h -= .14
        return mal(c, h)
    return f
def putz(c, flecken=.05):
    return lambda x, y: mal(c, 1 + .035 * n1(x, y) + flecken * n2(x, y) * .7)
def blech(c, rost=0):
    """Wellblech: senkrechte Wellen, waagerechte Stossfuge"""
    def f(x, y):
        w = math.sin(x / 4 * 2 * math.pi); h = 1 + .17 * w
        if y in (0, 1): h *= .72 if y == 0 else 1.12
        k = mal(c, h + .03 * n2(x, y)); r = rost * max(0, n1(x, y * .5) + n2(x, y * .35) * .5 - .25) * (1.4 if y > 22 or y < 3 else .8)
        return misch(k, (150, 84, 48), min(.8, r))
    return f
def platten(c, niet, linie):
    """Genietete Stahlplatten (Behaelter)"""
    def f(x, y):
        p, q = x % 16, y % 16
        if p == 0 or q == 0: return mal(c, .66)
        if p == 1 or q == 1: return mal(c, 1.14)
        if (p in (3, 14) and q % 4 == 3) or (q in (3, 14) and p % 4 == 3): return niet
        k = mal(c, 1 + .05 * n1(x, y) + .03 * n2(x, y)); s = max(0, n3(x * 1.5, y * .3) - .45) * .5
        return misch(k, linie, s)
    return f
def schindeln(farben, hoch=8, breit=8, rund=False):
    def f(x, y):
        r = y // hoch; xx = (x + (breit // 2 if r & 1 else 0)) % N; s = xx // breit; p, q = xx % breit, y % hoch; c = farben[int(zz(r, s, 21) * len(farben))]
        if rund and q >= hoch - 3 and abs(p - (breit - 1) / 2) > (hoch - q) * 1.1 + .3: return mal(farben[0], .42)
        if q == hoch - 1 or p == 0: return mal(c, .48)
        return mal(c, .88 + .2 * zz(r, s, 4) + (.17 if q == 0 else 0) + .05 * n2(x, y))
    return f
def stehfalz(c, patina):
    def f(x, y):
        p = x % 8; k = misch(c, patina, .5 + .5 * n1(x, y * .5)); return mal(k, .62 if p == 0 else 1.2 if p == 1 else .97 + .05 * n2(x, y))
    return f
def bretter(c, senkrecht=False, breit=8):
    def f(x, y):
        a, b = (y, x) if senkrecht else (x, y); r = b // breit; q = b % breit; fu = int(zz(r, 77) * N)
        h = .86 + .2 * zz(r, 5) + .09 * math.sin(a * .5 + 3 * n1(a, b * 3) + r * 2) + .05 * n2(a, b)
        if q == 0 or a == fu: h *= .5
        if q == 1: h *= 1.12
        return mal(c, h)
    return f
def beton(c, schal=16):
    def f(x, y):
        h = 1 + .06 * n1(x, y) + .05 * n2(x, y)
        if y % schal == 0 or x % 32 == 0: h *= .78
        if y % schal == 1: h *= 1.07
        if (x % 16, y % schal) in ((4, 5), (12, 5), (4, 12), (12, 12)): h *= .7
        return mal(c, h)
    return f
def rahmen(wand, innen, form):
    """Oeffnung in einer Wand; form(x, y) -> 0 Wand, 1 Gewaende, 2 innen"""
    def f(x, y):
        k = form(x, y); return wand(x, y) if k == 0 else innen(x, y) if k == 2 else mal((216, 204, 178), .92 + .06 * n2(x, y) - (.18 if form(x + 1, y) == 2 or form(x, y - 1) == 2 else 0))
    return f
def buntglas(x, y):
    a, b = x % 8, (y + (x // 8 % 2) * 4) % 8
    if x in (15, 16) or a == 0 or b == 0 : return (34, 32, 44)
    return mal([(62, 96, 158), (150, 60, 62), (190, 148, 70), (64, 124, 104), (92, 74, 140)][int(zz(x // 8, (y + (x // 8 % 2) * 4) // 8, 12) * 5)], .8 + .25 * zz(x // 3, y // 3))
def spitzbogen(x, y):
    """obere Haelfte eines zwei Bloecke breiten, spitzen Fensters"""
    def drin(r): return y >= 31 or (math.hypot(x - 15.5 + 14 * .55, (31 - y) * .86) < 14 * 1.55 - r and math.hypot(x - 15.5 - 14 * .55, (31 - y) * .86) < 14 * 1.55 - r and abs(x - 15.5) < 14 - r)
    return 2 if drin(2.6) else 1 if drin(0) else 0
def schacht(x, y): return 2 if abs(x - 15.5) < 11.4 else 1 if abs(x - 15.5) < 14 else 0
def schall(x, y): return (38, 34, 38) if y % 5 < 2 else mal((128, 100, 72), .8 + .3 * ((y % 5) == 2) + .06 * n2(x, y))
def dunkel(x, y): return mal((40, 38, 50), 1 + .12 * n1(x, y))
def fenster(rahmenfarbe, wand):
    """ein Fenster 1,5 x 2 Bloecke mit Sprossen, dunkel (leeres Haus)"""
    def f(x, y):
        if x < 4 or x > 27 or y < 3 or y > 28: return wand(x, y)
        if y > 26: return mal((214, 204, 184), 1.05 if y == 27 else .8)
        if x < 7 or x > 24 or y < 6 or x in (15, 16) or y in (13, 14): return mal(rahmenfarbe, .82 if x in (24, 16) or y == 14 else 1)
        c = misch((74, 94, 124), (42, 46, 62), y / 31); return misch(c, (196, 190, 200), .4) if 0 <= (x + y * .7) % 19 < 3.4 else c
    return f
def gelaender(x, y):
    """Bruecke: Brettergelaender mit Pfosten; oben Holm"""
    q = y % 16; p = x % 16
    if q in (1, 2, 3): return mal((212, 206, 190), 1.05 if q == 1 else .88)
    if p in (1, 2, 3): return mal((196, 188, 170), 1 if p == 1 else .84)
    if q in (8, 9): return mal((196, 188, 170), .9)
    return mal((92, 96, 104), .7 + .06 * n2(x, y))
def uhr(wand):
    def f(x, y):
        d = math.hypot(x - 15.5, y - 15.5)
        if d > 13.5: return wand(x, y)
        if d > 11.6: return (188, 150, 70) if y < 16 else (134, 98, 44)
        w = math.degrees(math.atan2(x - 15.5, 15.5 - y)) % 30
        if d > 8.6 and (w < 7 or w > 23): return (40, 36, 44)
        if (abs(x - 15.5) < 1.1 and 6 < y < 16) or (abs(y - 15.5 - (x - 15.5) * .45) < 1.2 and 15 < x < 22): return (40, 36, 44)
        return (238, 230, 208)
    return f
def tor(wand):
    def f(x, y):
        a = abs(x - 15.5); o = 12 - math.sqrt(max(0, 12 ** 2 - a * a)) if a < 12 else 99
        if a < 11.4 and y > 3 + o: 
            k = x // 4; return mal((112, 74, 46), (.5 if x % 4 == 0 else .9 + .2 * zz(k)) * (1.35 if y in (14, 24) else 1))
        if a < 14 and y > max(0, o - 1): return mal((206, 192, 164), .95)
        return wand(x, y)
    return f
def korn(x, y): return mal((222, 178, 84), .78 + .3 * zz(x // 2, y // 2, 1) + .12 * n1(x, y) - (.2 if (x + y * 2) % 7 == 0 else 0))
def wasser(x, y): return mal((82, 138, 160), .9 + .2 * n1(x, y) + .12 * math.sin(y * .8 + 2 * n1(x, y)))
def zbruch(farben, fuge):
    P = [(random.Random(i).uniform(0, 32), random.Random(i + 90).uniform(0, 32)) for i in range(18)]
    def f(x, y):
        d = sorted((math.hypot((x - a + 16) % 32 - 16, ((y - b + 16) % 32 - 16) * 1.5), i) for i, (a, b) in enumerate(P))
        if d[1][0] - d[0][0] < 1.3: return mal(fuge, .55)
        return mal(farben[d[0][1] % len(farben)], .75 + .35 * zz(d[0][1]) + .1 * n2(x, y))
    return f
def hbruch(x, y): return mal((196, 148, 98), .74 + .5 * zz(y, 2) + .12 * n2(x, y) if (x + int(zz(y) * 30)) % 32 >= 7 else .42)
def bbruch(x, y):
    h = .74 + .22 * n1(x, y) + .2 * n2(x, y); w = [yy + round(1.3 * math.sin(x * .2 + k * 2)) for k, yy in enumerate((6, 22))]
    return (150, 78, 44) if y in w else (70, 44, 34) if y - 1 in w else mal((190, 184, 174), h)
def pflaster(c, f): return quader(c, f, 8, 8)
def gras(x, y): return mal(misch((96, 122, 58), (74, 104, 50), .5 + .5 * n1(x, y)), .86 + .28 * zz(x, y))
def asphalt(x, y): return mal((82, 82, 90), .92 + .14 * zz(x, y) + .05 * n1(x, y))
def sand(x, y): return mal((226, 196, 138), 1 + .06 * math.sin(y * .8 + 2.4 * n1(x, y)) + .04 * n2(x, y))
def fluss(x, y): return mal(misch((58, 96, 118), (112, 152, 166), max(0, math.sin(y * .59 + 3 * n1(x, y))) ** 3), 1 + .05 * n2(x, y))
def schotter(x, y): return mal((142, 132, 118), .7 + .5 * zz(x // 2, y // 2) + .1 * n2(x, y))
def band(wand, farbe, zeichen):
    """Farbiges Band mit Muster, fuer Behaelter und Silo: jede Farbe ein Betrieb, keine echte Marke"""
    def f(x, y):
        if not 6 <= y < 26: return wand(x, y)
        if y in (6, 7, 24, 25): return (236, 228, 208)
        return (236, 228, 208) if zeichen(x, y) else mal(farbe, 1 + .16 * math.sin(x / 4 * 2 * math.pi))
    return f
aehre = lambda x, y: (x % 16 in (7, 8) and 9 < y < 23) or (abs(abs(x % 16 - 7.5) - (y - 9) % 4) < .8 and 9 < y < 20 and abs(x % 16 - 7.5) < 4)
welle = lambda x, y: abs(y - 13 - 2.4 * math.sin(x / 16 * 2 * math.pi)) < 1.4 or abs(y - 19 - 2.4 * math.sin(x / 16 * 2 * math.pi)) < 1.4

def auto(c):
    """Untere Haelfte eines Wagens von der Seite, 2 x 1 Bloecke, zweimal je Kachel. Das Dach ist ein eigener Kasten (auto in umgebung.mjs)"""
    def f(x, y):
        y %= 16
        if any(math.hypot(x - a, y - 12.5) < 3.4 for a in (6.5, 24.5)): return (30, 30, 34) if any(math.hypot(x - a, y - 12.5) > 1.5 for a in (6.5, 24.5) if abs(x - a) < 5) else (190, 190, 196)
        if y > 13: return (44, 42, 46)
        if x < 2 and 4 < y < 8: return (255, 240, 190)
        if x > 29 and 4 < y < 8: return (150, 30, 30)
        if x in (10, 19) and 1 < y < 11: return mal(c, .7)
        if y == 5 and x in (16, 17, 25, 26): return mal(c, .6)
        return mal(c, 1.2 if y < 2 else .78 if y > 11 else 1)
    return f
def gas(x, y):
    if 12 <= y < 20: return (236, 196, 60) if (x + y) // 4 % 2 else (44, 42, 46)
    return mal((206, 74, 58), 1.2 - .5 * abs((x % 16) - 5) / 11 + .03 * n2(x, y))
ROT, HELL, GELB, WEISS, OCKER = mauer([(196, 88, 62), (170, 70, 52), (208, 116, 80)], (190, 172, 150)), mauer([(214, 172, 112), (200, 154, 96), (224, 186, 130)], (150, 126, 100)), mauer([(208, 160, 84), (190, 140, 70), (220, 180, 108)], (132, 104, 74)), putz((236, 230, 214)), putz((222, 178, 104))
KLINKER = mauer([(112, 58, 58), (92, 50, 56), (132, 70, 62), (80, 52, 64)], (176, 164, 150))
WB = blech((198, 206, 208), .5); BLAU = platten((66, 142, 148), (150, 196, 192), (150, 92, 60)); SAND_ = quader((206, 178, 134), (118, 96, 72)); GRAU = quader((150, 152, 156), (74, 74, 82), 16, 16)
T = dict(
  ZIEGEL=ROT, KLINKER=KLINKER, GELBZIEGEL=GELB, HELLZIEGEL=HELL, KALK=WEISS, OCKER=OCKER, ROSA=putz((214, 146, 128)), MINT=putz((158, 190, 168)), BLAUPUTZ=putz((132, 160, 188)), RUSSZIEGEL=mauer([(104, 76, 70), (86, 66, 64), (122, 84, 72)], (72, 62, 60)),
  SANDSTEIN=SAND_, GRANIT=GRAU, BETON=beton((206, 200, 186)), ROHBETON=beton((168, 166, 162)), DECKPLATTE=beton((186, 176, 158), 32),
  WELLBLECH=WB, ROSTBLECH=blech((176, 128, 96), 1.2), TANK=BLAU, KUPFER=stehfalz((104, 170, 146), (140, 194, 168)), ZINK=stehfalz((146, 154, 168), (170, 178, 188)), SCHIEFER=schindeln([(78, 84, 108), (66, 72, 94), (92, 98, 120)], 8, 8), BIBER=schindeln([(184, 80, 56), (160, 66, 48), (200, 100, 66)], 8, 8, True), TEER=putz((78, 74, 80), .12), STROH=bretter((198, 162, 92), True, 4),
  BALKEN=bretter((150, 102, 62)), LATTEN=bretter((186, 142, 92), True), GRUENHOLZ=bretter((92, 128, 92), True), ROTHOLZ=bretter((168, 62, 50), True), GRAUHOLZ=bretter((142, 134, 126)),
  KFENSTER=rahmen(WEISS, buntglas, schacht), KSPITZE=rahmen(WEISS, buntglas, spitzbogen), GLOCKE=rahmen(WEISS, schall, spitzbogen), UHR=uhr(WEISS), KTOR=tor(WEISS), ZTOR=tor(KLINKER), FENSTER=fenster((232, 226, 212), ROT), FENSTERH=fenster((238, 232, 220), HELL), FENSTERO=fenster((92, 70, 54), OCKER), FENSTERM=fenster((240, 236, 224), putz((158, 190, 168))), FENSTERB=fenster((236, 230, 218), beton((206, 200, 186))),
  GELAENDER=gelaender, KORNBAND=band(WB, (196, 82, 58), aehre), WASSERBAND=band(BLAU, (40, 92, 122), welle), KORN=korn, WASSER=wasser,
  ZBRUCH=zbruch([(206, 96, 66), (160, 70, 52), (200, 180, 158)], (120, 90, 80)), HBRUCH=hbruch, BBRUCH=bbruch, INNEN=putz((196, 182, 150)), INNENB=putz((170, 186, 180)),
  PFLASTER=pflaster((150, 142, 134), (84, 78, 78)), GRAS=gras, ASPHALT=asphalt, SAND=sand, FLUSS=fluss, SCHOTTER=schotter, SCHUTT=schotter,
  LAUB=lambda x, y: mal(misch((70, 112, 54), (112, 144, 66), .5 + .5 * n2(x, y)), .7 + .5 * zz(x // 2, y // 2)), KIES=lambda x, y: mal((190, 172, 140), .84 + .26 * zz(x, y) + .06 * n1(x, y)), KTORS=rahmen(SAND_, dunkel, spitzbogen),
  AUTOROT=auto((200, 58, 48)), AUTOBLAU=auto((66, 110, 176)), AUTOGELB=auto((236, 186, 50)), AUTOGRAU=auto((150, 150, 140)), GASTANK=gas, KAUFSCHILD=band(putz((238, 226, 200)), (176, 52, 66), lambda x, y: 10 < y < 22 and (x % 8 in (2, 3) or (y in (11, 12, 16, 17) and 2 <= x % 8 < 6))),
  LADEN=bretter((158, 122, 80)), GLAS=lambda x, y: misch((74, 98, 128), (190, 196, 206), .55 if 0 <= (x + y) % 32 < 6 else .08 + .05 * n1(x, y)), MARKISE=lambda x, y: mal((206, 66, 56) if x // 4 % 2 else (238, 230, 214), 1 - .12 * (y % 16 > 13)))


# ---- Zusaetze ----
def leuchtfenster(rahmenfarbe, wand, warm=(255, 206, 104)):
    """Fenster mit Licht dahinter: nach unten heller, ein Schatten vom Vorhang"""
    def f(x, y):
        if x < 4 or x > 27 or y < 3 or y > 28: return wand(x, y)
        if y > 26: return mal((230, 200, 150), 1.05 if y == 27 else .8)
        if x < 7 or x > 24 or y < 6 or x in (15, 16) or y in (13, 14): return mal(rahmenfarbe, .72)
        h = .80 + .22 * (1 - abs(x - 15.5) / 9) * (1 - abs(y - 17) / 13); return mal(misch(warm, (255, 246, 200), max(0, 1 - math.hypot(x - 15.5, y - 16) / 9)), h * (.74 if x in (7, 8, 23, 24) else 1))
    return f
SCHRIFT = {'A': (14, 17, 17, 31, 17, 17, 17), 'B': (30, 17, 17, 30, 17, 17, 30), 'C': (14, 17, 16, 16, 16, 17, 14), 'D': (30, 17, 17, 17, 17, 17, 30), 'E': (31, 16, 16, 30, 16, 16, 31), 'F': (31, 16, 16, 30, 16, 16, 16), 'G': (14, 17, 16, 23, 17, 17, 15), 'H': (17, 17, 17, 31, 17, 17, 17), 'I': (14, 4, 4, 4, 4, 4, 14),
           'K': (17, 18, 20, 24, 20, 18, 17), 'L': (16, 16, 16, 16, 16, 16, 31), 'M': (17, 27, 21, 21, 17, 17, 17), 'N': (17, 25, 21, 19, 17, 17, 17), 'O': (14, 17, 17, 17, 17, 17, 14), 'P': (30, 17, 17, 30, 16, 16, 16), 'R': (30, 17, 17, 30, 20, 18, 17), 'S': (15, 16, 16, 14, 1, 1, 30), 'T': (31, 4, 4, 4, 4, 4, 4), 'U': (17, 17, 17, 17, 17, 17, 14), 'Z': (31, 1, 2, 4, 8, 16, 31), ' ': (0,) * 7}
def schild(zeilen, grund, farbe, rand):
    """Ein oder zwei Zeilen zu hoechstens fuenf Buchstaben. Eine Zeile fuellt die obere Haelfte (y 0 bis 15), die untere wiederholt sie"""
    def f(x, y):
        z = zeilen[(y // 16) % len(zeilen)]; q = y % 16; b = len(z) * 6 - 1; a = (32 - b) // 2
        if q in (0, 15) or x in (0, 31): return rand
        u, v = x - a, q - 4
        if 0 <= u < b and 0 <= v < 7 and u % 6 < 5 and SCHRIFT[z[u // 6]][v] >> (4 - u % 6) & 1: return farbe
        if 1 <= u < b + 1 and 1 <= v < 8 and (u - 1) % 6 < 5 and SCHRIFT[z[(u - 1) // 6]][v - 1] >> (4 - (u - 1) % 6) & 1: return mal(grund, .55)
        return mal(grund, 1.06 - .012 * q)
    return f
def zifferblatt(x, y):
    """Uhr, die Scheibe fuellt die ganze Kachel; die Ecken sind Wand und werden von der Form weggeschnitten. Leuchtet nachts"""
    dx, dy = x - 15.5, y - 15.5; d = math.hypot(dx, dy)
    if d > 15.2: return (70, 56, 40)
    if d > 13.6: return (206, 162, 72) if dy < 0 else (150, 108, 46)
    w = math.degrees(math.atan2(dx, -dy)) % 30; s = min(w, 30 - w)
    if 9.6 < d < 12.6 and s * d < 60: return (46, 36, 40)
    if abs(dx) < 1.1 and -10.4 < dy < 1.5: return (46, 36, 40)                  # Minute auf zwoelf
    if abs(dy * .80 - dx * .56) < 1.2 and -.5 < dx < 7 and dy > -1: return (46, 36, 40)      # Stunde auf vier
    if d < 1.8: return (150, 108, 46)
    return misch((255, 250, 226), (252, 222, 150), d / 13)
def giebelholz(x, y): return bretter((196, 172, 132), True)(x, y)
def wellwasser(x, y):
    """Wasser von oben: helle Netze auf Blaugruen"""
    a = math.sin(x * math.pi / 8 + 1.6 * math.sin(y * math.pi / 16) + 1.2 * n1(x, y)); b = math.sin(y * math.pi / 8 + 1.4 * math.sin(x * math.pi / 16 + 2) + n1(y, x)); h = max(0, 1 - abs(a + b) * 1.7)
    return misch(misch((44, 108, 138), (64, 138, 158), .5 + .5 * n1(x, y)), (178, 220, 220), h * .62)
def nachtwasser(x, y): return mal(misch((30, 50, 84), (150, 170, 200), max(0, math.sin(y * math.pi / 8 + 2 * n1(x, y))) ** 6 * .5), 1)
def gleis(x, y):
    """Schotter mit Schwellen, zwei Schienen laengs (u), 2 Bloecke breit"""
    if y in (6, 7, 24, 25): return (196, 190, 184) if y in (6, 24) else (96, 74, 62)
    if x % 8 < 4 and 2 < y < 29: return mal((112, 84, 62), .86 + .2 * zz(x // 8, 3) + .08 * n2(x, y))
    return schotter(x, y)
def fahrbahn(x, y):
    """Strasse laengs u: Mittelstrich in der Kachelmitte"""
    return (226, 222, 206) if y in (15, 16) and x % 32 < 18 else mal((104, 102, 108), 1 + .06 * n1(x, y) + .10 * n2(x, y))
def nass(x, y):
    """Nasses Pflaster: dunkel, blaue Lichter auf den Steinen"""
    c = quader((112, 116, 126), (52, 54, 64), 8, 8)(x, y); return misch(c, (176, 192, 214), max(0, n1(x * 1.0, y) + .5 * n2(x, y) - .15) * .55)
def schaufenster(x, y):
    """Auslage: Rahmen, tiefer Laden, Licht oben, Kisten unten"""
    if x < 2 or x > 29 or y < 2 or y > 29: return mal((58, 96, 84), .8 if x > 29 or y > 29 else 1.15)
    c = misch((96, 108, 126), (46, 46, 62), y / 31)
    if y > 20 and (x // 5) % 2 == 0: c = [(206, 92, 60), (222, 176, 76), (120, 156, 84)][x // 10 % 3]; c = mal(c, .8 if y > 25 else .95)
    return misch(c, (226, 232, 238), .42) if 0 <= (x + y * .8) % 26 < 4 else c
def reifen(x, y): return (30, 30, 34)
def wuerfelputz(x, y): return mal((244, 240, 230), 1 + .03 * n1(x, y) + .03 * n2(x, y) - (.10 if y % 32 == 0 else 0))
def bullauge(wand):
    def f(x, y):
        d = math.hypot(x - 15.5, y - 15.5)
        if d > 11: return wand(x, y)
        if d > 8.6: return (222, 214, 196) if y < 16 else (160, 150, 136)
        return misch((86, 122, 152), (40, 52, 74), y / 31) if (x + y) % 21 > 3 else (196, 208, 218)
    return f
def fachwerk(x, y):
    """Weisser Putz mit dunklen Balken: Pfosten, Riegel, eine Strebe"""
    if x < 4 or y < 4 or abs((x - 4) - (31 - y)) < 2.6 and x > 4: return mal((96, 66, 48), .88 + .2 * zz(x // 4, y // 4) + .08 * n2(x, y))
    return mal((238, 226, 200), 1 + .04 * n1(x, y) + .04 * n2(x, y))
def absperr(x, y): return (238, 190, 44) if (x + y) % 16 < 8 else (40, 36, 42)
def segel(x, y): return mal((240, 236, 224), 1 - .1 * (x % 16 == 0))
def lack(c): return lambda x, y: mal(c, 1.12 if (x + y) % 32 in (6, 7, 8) else 1)
def lampe(x, y): return (255, 238, 176)
NACHTZIEGEL = mauer([(96, 72, 88), (84, 62, 82), (110, 80, 90)], (120, 108, 116))
NEU = {k: v for k, v in T.items() if k not in ('ZIEGEL', 'SCHUTT', 'ZBRUCH', 'HBRUCH', 'BBRUCH', 'PFLASTER', 'GRAS', 'ASPHALT', 'SAND', 'BETON', 'LADEN', 'FENSTER', 'INNEN', 'INNENB', 'WASSER')}
NEU |= dict(GBRUCH=zbruch([(150, 152, 160), (118, 120, 130), (182, 180, 178)], (86, 86, 94)), SBRUCH=zbruch([(214, 184, 138), (180, 148, 108), (232, 210, 170)], (128, 106, 84)), FENSTERR=fenster((240, 234, 218), bretter((168, 62, 50), True)), FENSTERZ=fenster((232, 226, 212), ROT), FENSTERK=fenster((214, 206, 196), KLINKER), LICHTK=leuchtfenster((120, 92, 70), KLINKER), LICHTH=leuchtfenster((120, 92, 70), HELL), LICHTO=leuchtfenster((120, 92, 70), OCKER),
            LICHTG=leuchtfenster((120, 92, 70), putz((158, 190, 168))), FENSTERW=fenster((92, 128, 140), wuerfelputz), FENSTERA=fenster((236, 230, 218), putz((214, 146, 128))), WEISSPUTZ=wuerfelputz, BULLAUGE=bullauge(wuerfelputz), FACHWERK=fachwerk, SCHAUFENSTER=schaufenster,
            ZIFFER=zifferblatt, SCHILDHOTEL=schild(['HOTEL'], (32, 70, 92), (255, 232, 150), (232, 190, 92)), SCHILDMARKT=schild(['MARKT'], (176, 52, 46), (255, 240, 206), (240, 206, 120)), SCHILDAUTO=schild(['AUTO', 'HAUS'], (38, 84, 150), (250, 250, 246), (220, 226, 232)), SCHILDKORN=schild(['KORN'], (60, 110, 74), (252, 236, 190), (226, 214, 170)),
            WELLEN=wellwasser, NACHTWASSER=nachtwasser, GLEIS=gleis, FAHRBAHN=fahrbahn, NASS=nass, WARNUNG=absperr, LACKROT=lack((200, 58, 48)), LACKBLAU=lack((66, 110, 176)), LACKGELB=lack((236, 186, 50)), LACKGRAU=lack((150, 150, 140)), LAMPE=lampe, STAHL=bretter((92, 104, 118), True, 16), KUPFERROT=stehfalz((176, 104, 72), (196, 124, 86)), BRONZE=lambda x, y: mal((196, 148, 66), 1.1 - .5 * abs(x % 32 - 12) / 20 + .05 * n2(x, y)))
OHNE_RISSE = 'GBRUCH SBRUCH LACKROT LACKBLAU LACKGELB LACKGRAU KIES FLUSS SCHOTTER LAUB KORN WELLEN NACHTWASSER GLEIS FAHRBAHN NASS SCHILDHOTEL SCHILDMARKT SCHILDAUTO SCHILDKORN ZIFFER LAMPE AUTOROT AUTOBLAU AUTOGELB AUTOGRAU GASTANK WARNUNG SCHAUFENSTER'.split()

# ---- Bilder: Baeume und Laternen 32x64 RGBA16, Horizonte 128x32 I4. rom:/kleid/bilder.bin ----
BAEUME = ['BAUM', 'PAPPEL', 'PALME', 'LATERNE', 'TANNE', 'BIRKE', 'SCHILF']
HORIZONTE = ['STADT', 'HUEGEL', 'HAFEN', 'WERK', 'WALD', 'MEER', 'ALTSTADT']
def _kugeln(x, y, liste, farbe):
    best = None
    for a, b, r in liste:
        d = math.hypot(x - a, y - b) + 1.1 * n2(x, y % 32)
        if d < r:
            h = .60 + .5 * ((a - x) * .55 + (b - y) * .8) / r; best = h if best is None else max(best, h)
    return None if best is None else mal(farbe, max(.38, best) + .10 * n2(x * 2, y * 2 % 32))
def _pappel(x, y):
    z = random.Random(8); k = [(16 + z.uniform(-3.2, 3.2), 6 + i * 2.0, 2.6 + 3.6 * math.sin(math.pi * min(1, (i + 1) / 24)) ** .7) for i in range(24)]
    c = _kugeln(x, y, k, (92, 122, 66)); return (c, 1) if c else (mal((100, 78, 60), 1.1 - .12 * (x - 14)), 1) if abs(x - 16) < 1.6 and y > 44 else ((70, 90, 50), 0)
def _palme(x, y):
    for i, (dx, dy) in enumerate(((-15, 4), (-13, -5), (-6, -9), (3, -10), (12, -6), (15, 4), (-10, 11), (10, 11))):      # Wedel: Bogen vom Schopf nach aussen, haengend
        for s in range(1, 25):
            t = s / 24; px = 16 + dx * t; py = 14 + dy * t * 1.2 + 9 * t * t; b = 2.6 * math.sin(math.pi * min(1, t * .85 + .12))
            if abs(x - px) < .9 and -1 <= y - py < b: return mal((104, 146, 66), 1.25 - .5 * (y - py) / max(1, b) - .06 * i), 1
    if math.hypot(x - 16, y - 16) < 3: return (112, 82, 50), 1
    m = 16 + 2.6 * math.sin((y - 14) / 50 * 2.2); return (mal((168, 134, 96), (.8 if y % 4 == 0 else 1.05) - .1 * (x - m)), 1) if y > 14 and abs(x - m) < 1.5 + (y - 14) * .012 else ((90, 120, 60), 0)
def _laterne(x, y):
    d = math.hypot((x - 16) * 1.0, y - 8)
    if 2 <= y < 4 and abs(x - 16) < 6 - (4 - y): return (44, 42, 50), 1
    if 4 <= y < 14 and abs(x - 16) < 5.4 - (y - 4) * .22: return ((54, 50, 58) if x in (12, 20) or abs(abs(x - 16) - (5.4 - (y - 4) * .22)) < 1 else misch((255, 250, 210), (255, 196, 90), min(1, d / 6))), 1
    if 14 <= y < 16 and abs(x - 16) < 4: return (44, 42, 50), 1
    if y >= 16 and abs(x - 16) < (1.2 if y < 54 else 2.6): return mal((62, 60, 70), 1.2 if x < 16 else .85), 1
    return (60, 50, 50), 0
def _tanne(x, y):
    if y < 56:
        q = (y % 14) / 14; b = (1.5 + y * .22) * (.62 + .5 * q)
        if abs(x - 16) < b + 1.0 * n2(x, y % 32): return mal((56, 92, 66), 1.15 - .5 * q + .25 * (16 - x) / 16 + .14 * n2(x * 2, y * 2 % 32)), 1
    return (mal((96, 72, 56), 1), 1) if abs(x - 16) < 2 and y > 50 else ((50, 80, 60), 0)
def _birke(x, y):
    z = random.Random(15); k = [(16 + z.uniform(-10, 10), 18 + z.uniform(-14, 15), z.uniform(3, 6)) for _ in range(22)]
    c = _kugeln(x, y, [q for q in k if abs(q[0] - 16) + q[2] < 16.5], (178, 172, 74)); return (c, 1) if c else ((mal((226, 220, 210), .3 if (y * 7 + x) % 11 == 0 else 1.05 - .1 * (x - 15)), 1) if abs(x - 16) < 1.5 and y > 22 else ((150, 146, 70), 0))
def _schilf(x, y):
    for i in range(15):
        z = random.Random(i * 3 + 1); fx, h, n = 3 + i * 1.85, z.uniform(18, 52), z.uniform(-5, 5); t = (63 - y) / h
        if 0 <= t <= 1 and abs(x - (fx + n * t * t)) < 1.0 - .4 * t: return mal((150, 156, 84) if i % 3 else (120, 134, 72), .6 + .5 * t), 1
        if .84 < t < 1.02 and i % 4 == 0 and abs(x - (fx + n * t * t)) < 1.6: return (120, 82, 52), 1
    return (120, 130, 70), 0
def _horizont(art):
    """0 leer, sonst Tiefe: 6 fern, 12 nah. Nahtlos in x"""
    f = [[0] * 128 for _ in range(32)]; z = random.Random(len(art) * 7 + 5)
    def saeule(x, h, t, b=1):
        for i in range(b):
            for j in range(int(min(31, h))): f[31 - j][(x + i) % 128] = t
    def strich(x0, y0, x1, y1, t):
        n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
        for i in range(n + 1): f[max(0, min(31, 31 - round(y0 + (y1 - y0) * i / n)))][round(x0 + (x1 - x0) * i / n) % 128] = t
    def huegel(t, a, b, k, p):
        for x in range(128): saeule(x, a + b * (math.sin(x * k * math.pi / 64 + p) + .45 * math.sin(x * (2 * k + 1) * math.pi / 64 + p * 2)), t)
    if art == 'HUEGEL': huegel(5, 13, 7, 2, 1); huegel(9, 8, 4, 3, 4); huegel(13, 4, 1.6, 5, 2)
    if art == 'WALD':
        huegel(5, 12, 4, 2, 0)
        for x in range(0, 128, 3):
            h = z.randint(7, 14)
            for i in range(-2, 3): saeule(x + i, h - abs(i) * 2.4, 12)
    if art == 'MEER':
        saeule(0, 5, 7, 128)
        for x, h in ((20, 13), (84, 10)):
            for i in range(h // 2 + 1): saeule(x + i, 5 + h - i * 2, 13)
            saeule(x - 3, 7, 13, h)
    if art == 'HAFEN':
        for x in range(0, 128, 9): saeule(x, z.randint(5, 9), 6, 8)
        for x in (10, 52, 97):      # Kraene: zwei Beine, Ausleger, Turm
            for q in (0, 1, 8, 9): saeule(x + q, 16, 12)
            strich(x - 9, 17, x + 20, 17, 12); strich(x - 9, 18, x + 20, 18, 12); strich(x + 4, 18, x + 4, 25, 12); strich(x + 4, 25, x + 20, 18, 12); strich(x + 4, 25, x - 9, 18, 12)
        for x in (34, 78, 118): saeule(x, 14, 9, 6); saeule(x + 1, 20, 9, 2)
    if art == 'WERK':
        for x in range(0, 128, 8):
            for i in range(8): saeule(x + i, 7 + i * .6, 7)
        for x, h in ((9, 26), (17, 22), (46, 28), (77, 20), (84, 27), (110, 24)): saeule(x, h, 12, 3); saeule(x - 1, 6, 12, 5)
        for x in (58, 96):
            for i in range(-6, 7): saeule(x + i, 13 + math.sqrt(36 - i * i) * .6, 10)
    if art == 'ALTSTADT':
        for tief, hoch, seed in ((6, 9, 2), (12, 5, 9)):
            z = random.Random(seed); x = 0
            while x < 128:
                b = z.randint(6, 10); h = hoch + z.randint(0, 4)
                for i in range(b): saeule(x + i, h + (b / 2 - abs(i - b / 2 + .5)) * 1.3, tief)
                if tief == 12:
                    for i in range(1, b - 1, 2):
                        if z.random() < .6: f[31 - z.randint(2, h - 1)][(x + i) % 128] = 1      # Licht im Fenster, Himmelsfarbe
                x += b
        for x, h in ((30, 24), (92, 28)):
            for i in range(-3, 4): saeule(x + i, 14 + max(0, (h - 14) * (1 - abs(i) / 3.2)), 9)
    return f
def bilder(ziel, baum, stadt, c16):
    import struct
    F = [baum, _pappel, _palme, _laterne, _tanne, _birke, _schilf]
    b = b''.join(struct.pack('>H', c16(*f(x, y))) for f in F for y in range(64) for x in range(32))
    for h in HORIZONTE:
        f = stadt if h == 'STADT' else _horizont(h); b += bytes(max(0, min(15, r[x])) << 4 | max(0, min(15, r[x + 1])) for r in f for x in range(0, 128, 2))
    ziel.write_bytes(b); return F

# ---- Schadensmodus (Level 101, 102) ----
def scheibe(x, y):
    """Fenster, ein Block breit und hoch: heller Rahmen, blaues Glas mit Spiegelung"""
    p, q = x % 16, y % 16
    if p in (0, 15) or q in (0, 15): return (222, 214, 196)
    if p in (1, 14) or q in (1, 14): return (120, 112, 104)
    c = misch((126, 168, 200), (58, 78, 112), q / 15); return misch(c, (236, 240, 244), .55) if 4 <= (p + q) % 16 < 7 else c
def schau(x, y):
    """Schaufenster, 1 Block breit, 2 hoch, zwei Auslagen: links Kleid und Hut, rechts Leuchte und Taschen"""
    p, q = x % 16, y
    if p in (0, 15) or q == 0: return (236, 196, 96) if q > 1 else (150, 40, 40)
    if q < 5: return (196, 44, 48) if q < 4 else (110, 24, 32)
    if q > 28: return (92, 66, 52)
    g = misch((255, 238, 178), (238, 178, 104), (q - 5) / 24); g = mal(g, 1 - .10 * abs(p - 7.5) / 7.5)
    if x < 16:
        if math.hypot(p - 7.5, q - 9.5) < 1.9: return (244, 206, 170)
        if q == 7 and 4 <= p <= 11: return (52, 44, 92)
        if 12 <= q < 17 and abs(p - 7.5) < 2.6: return (206, 40, 84)
        if 17 <= q < 26 and abs(p - 7.5) < 2.0 + (q - 17) * .42: return mal((206, 40, 84), 1.12 if p < 7 else .82)
        if q in (26, 27) and p in (7, 8): return (80, 60, 50)
    else:
        if 6 <= q < 12 and abs(p - 7.5) < 1.6 + (q - 6) * .55: return (255, 252, 226)
        if 12 <= q < 18 and p in (7, 8): return (90, 74, 70)
        if q == 18: return (110, 78, 58)
        if 21 <= q < 28 and 2 <= p < 7: return (40, 128, 148) if q > 21 else (28, 90, 110)
        if 20 <= q < 28 and 8 <= p < 14: return (232, 130, 40) if (p - 8) % 5 or q > 23 else (150, 74, 24)
    return misch(g, (255, 255, 250), .4) if (p + q) % 20 < 2 else g
def kisten(x, y):
    """Speicherfenster am Abend: warmes Licht, davor gestapelte Kisten"""
    p, q = x % 16, y
    if p in (0, 15) or q in (0, 1, 30, 31): return (70, 60, 62)
    if p in (7, 8) and q < 16 or q == 9: return (96, 82, 78)
    if q >= 14:
        a, b = (p + (4 if x >= 16 else 0)) % 8, (q - 14) % 8
        if q >= (14 if (x // 8) % 3 else 22): return (112, 74, 40) if a == 0 or b == 0 else mal((206, 150, 86), .9 + .2 * zz(x // 8, q // 8)) if (a + b) % 8 else (150, 104, 58)
    return misch((255, 226, 146), (240, 160, 80), q / 31)
def gitter(x, y):
    """Kranturm: Winkelstahl mit Streben, dahinter dunkel"""
    p, q = x % 32, y % 32; d = min(abs(p - q), abs(31 - p - q))
    if p < 3 or p > 28 or q < 2 or q > 29: return mal((236, 158, 44), 1.12 if p in (0, 29) or q == 0 else .82)
    if d < 2: return mal((226, 146, 40), 1.1 if d < 1 else .74)
    return mal((52, 50, 66), 1 + .15 * n1(x, y))
def kranhaus(x, y):
    q = y % 32
    if q in (0, 1): return (120, 78, 30)
    if 8 <= q < 13: return (40, 38, 44) if (x + q) // 4 % 2 else (244, 196, 52)
    if 16 <= q < 27 and 4 <= x % 16 < 13: return (56, 62, 84) if x % 16 in (4, 12) or q in (16, 26) else misch((150, 196, 214), (84, 112, 140), (q - 16) / 11)
    return mal((236, 170, 52), 1 + .10 * math.sin(x / 4 * 2 * math.pi) + .05 * n2(x, y))
NEU |= dict(SCHEIBE=scheibe, SCHAU=schau, KISTEN=kisten, GITTER=gitter, KRANHAUS=kranhaus, SIGNALROT=putz((206, 58, 48)))
