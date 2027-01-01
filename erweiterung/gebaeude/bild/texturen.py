#!/usr/bin/env python3
"""Erzeugt alle neuen Texturen der Gebaeude. Nur Standardbibliothek, fester Zufall, keine fremden Bilder.
texturen.py ZIELORDNER -> texturen.rgb (32x32x3 je Textur, hintereinander), texturen.json (Namen, Farbzahl), tafel.ppm (Uebersicht, 4-fach)
Jede Textur ist 32x32 Punkte fuer 2x2 Bloecke, kachelbar, hoechstens 16 Farben in 15 Bit. Damit passt sie auf
N64 (CI4: 512 Byte + 32 Byte Palette), PS1 (halbiert auf vier Kacheln 16x16x4 = 512 Byte + 32 Byte Palette) und als Vorlage fuer das SNES."""
import json, math, random, sys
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
    """Seite eines Wagens, 2 x 1 Bloecke (untere Haelfte der Kachel)"""
    def f(x, y):
        y -= 16
        if y < 0: return mal(c, 1.05)
        if any(math.hypot(x - a, y - 12.5) < 3.4 for a in (6.5, 24.5)): return (30, 30, 34) if any(math.hypot(x - a, y - 12.5) > 1.5 for a in (6.5, 24.5) if abs(x - a) < 5) else (190, 190, 196)
        if y > 13: return (44, 42, 46)
        if 1 <= y < 6 and 5 < x < 27: return mal(c, .7) if x in (15, 16) else (74, 98, 126) if (x + y) % 9 > 2 else (170, 186, 200)
        return mal(c, 1.15 if y == 6 else .8 if y > 11 else 1)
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

def sechzehn(px):
    """Farben auf hoechstens 16 senken: Schnitt durch die Mitte des breitesten Kastens, danach auf 15 Bit runden"""
    K = [list(px)]
    while len(K) < 16:
        best = max(range(len(K)), key=lambda i: 0 if len(K[i]) < 2 else max(max(c[a] for c in K[i]) - min(c[a] for c in K[i]) for a in range(3)) * len(K[i]) ** .35); k = K[best]
        a = max(range(3), key=lambda a: max(c[a] for c in k) - min(c[a] for c in k)); k = sorted(k, key=lambda c: c[a]); w = (k[0][a] + k[-1][a]) / 2; m = next((i for i, c in enumerate(k) if c[a] > w), 0)
        if not m: break
        K[best:best + 1] = [k[:m], k[m:]]
    P = [tuple(min(31, max(0, round(sum(c[a] for c in k) / len(k) / 255 * 31))) for a in range(3)) for k in K]; P = sorted(set(P))
    return P, [min(range(len(P)), key=lambda i: sum((P[i][a] * 255 / 31 - c[a]) ** 2 for a in range(3))) for c in px]
if __name__ == '__main__':
    z = sys.argv[1]; roh = bytearray(); info = []; bilder = []
    for name, f in T.items():
        P, I = sechzehn([tuple(min(255, max(0, v)) for v in f(x, y)) for y in range(N) for x in range(N)]); b = bytes(v * 255 // 31 for i in I for v in P[i]); roh += b; bilder.append(b); info.append({'name': name, 'farben': len(P)})
    open(z + '/texturen.rgb', 'wb').write(roh); json.dump(info, open(z + '/texturen.json', 'w'))
    s = 12; n = -(-len(bilder) // s); W = s * 66; H = n * 66; aus = bytearray(W * H * 3)
    for k, b in enumerate(bilder):
        for y in range(64):
            for x in range(64):
                q = (y % 32 * 32 + x % 32) * 3; o = ((k // s * 66 + y) * W + k % s * 66 + x) * 3; aus[o:o + 3] = b[q:q + 3]
    open(z + '/tafel.ppm', 'wb').write(b'P6 %d %d 255\n' % (W, H) + aus); print(len(info), 'Texturen, hoechstens', max(i['farben'] for i in info), 'Farben')
