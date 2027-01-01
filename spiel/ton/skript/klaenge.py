"""Alle Geraeusche von Bruchlast. Jede Funktion bekommt einen Zufallsgenerator und liefert
44,1 kHz mono. Dieselbe Funktion mit anderem Samen ergibt eine zweite Fassung (N64)."""
import zlib
import numpy as np
from dsp import *

# Eigenschwingungen der Stoffe, erfunden und abgestimmt: (Hz, Staerke, Abklingzeit)
ZIEGEL = [(590, .9, .07), (1120, .8, .055), (1790, .7, .045), (2870, .5, .03), (4300, .3, .02)]
HOLZ = [(205, 1.0, .16), (455, .9, .12), (780, .6, .09), (1290, .45, .06), (2150, .25, .035)]
BETON = [(410, .7, .06), (960, .8, .045), (1730, .7, .035), (2650, .6, .025), (4100, .4, .018)]
STAHL = [(312, .5, .9), (741, .5, .8), (1187, .6, .7), (1843, .5, .55), (2710, .4, .4), (3890, .25, .3)]


def klick(z, von, bis, dauer):
    n = int(dauer * 6 * SR)
    return band(z.standard_normal(n), von, bis) * huelle(n, .0002, dauer * 3)


def brocken(z, stoff, tiefer=1.0, dauer=1.0):
    """Ein kleines Stueck schlaegt an: Klick und Eigenschwingungen."""
    n = int(max(d for _, _, d in stoff) * dauer * 1.1 * SR) + 300
    x = moden(n, [(f / tiefer, a * z.uniform(.4, 1), d * dauer) for f, a, d in stoff], z, .12)
    k = klick(z, 1500, 7000, .0015); x[:len(k)] += .8 * k[:n]
    return x


def koerner(z, n, zeiten, staerken, hz, dauer):
    """Viele kurze Koerner. hz und dauer sind (von, bis)."""
    x = np.zeros(n)
    for t, s in zip(zeiten, staerken):
        f = np.exp(z.uniform(np.log(hz[0]), np.log(hz[1]))); d = z.uniform(*dauer)
        m = int(d * 1.2 * SR) + 60
        g = moden(m, [(f, 1, d), (f * z.uniform(1.6, 2.3), .5, d * .6)], z)
        g += .5 * z.standard_normal(m) * huelle(m, .0002, d * .35)
        leg(x, g, t, s)
    return x


def folge(z, anzahl, dauer, form=1.0):
    """Zufaellige Zeitpunkte; form > 1 draengt sie an den Anfang, < 1 ans Ende."""
    return np.sort(z.uniform(0, 1, anzahl) ** form) * dauer


# ---------------------------------------------------------------- Werkzeuge
def hammer(z, stoff, bass, kruemel, n_s=.38, dumpf=6000):
    n = int(n_s * SR); x = 2.4 * moden(n, stoff, z, .03)
    k = klick(z, 900, dumpf, .004); x[:len(k)] += 2.4 * k
    r = band(farbe(z, n, -2), 300, dumpf); x += .5 * r * huelle(n, .0008, .11)            # Broeseln
    x += 1.0 * saettigen(schlag(n, bass * 1.9, bass, .018, .15), 2.2)
    t = .035 + folge(z, kruemel[0], .2, 1.5)
    x += koerner(z, n, t, .42 * (1 - t / .3) * z.uniform(.3, 1, len(t)), kruemel[1], (.006, .02))
    return saettigen(x / 2.8, 2.0)


def hammer_ziegel(z): return hammer(z, ZIEGEL, 105, (16, (1400, 4800)))
def hammer_holz(z): return hammer(z, HOLZ, 120, (5, (700, 2200)), dumpf=3600)
def hammer_beton(z): return hammer(z, BETON, 82, (26, (2200, 6500)), dumpf=8000)


def kanone(z):
    n = int(1.15 * SR); t = zeit(1.15)
    x = 1.05 * saettigen(schlag(n, 190, 48, .06, .75), 3.0)
    r = farbe(z, n, -3); x += 1.5 * band(r, 60, 3200) * huelle(n, .001, .33)
    x += 1.0 * band(r, 110, 900) * huelle(n, .004, .95)
    k = klick(z, 1200, 9000, .006); x[:len(k)] += 1.5 * k
    x += .22 * moden(n, [(338, 1, .5), (517, .7, .4), (893, .4, .28)], z, .01)       # Rohr
    return saettigen(x / 2.4, 1.4)


def ladung(z):
    """Magnet schnappt an, dann rastet der Schalter ein."""
    n = int(.3 * SR); x = np.zeros(n)
    a = moden(int(.12 * SR), [(248, .7, .07), (980, .7, .05), (1870, .7, .06), (3140, .5, .045)], z)
    k = klick(z, 1500, 7000, .002); a[:len(k)] += k
    b = moden(int(.1 * SR), [(1430, .7, .03), (2690, .6, .04), (4380, .4, .03)], z)
    b[:len(k)] += .7 * klick(z, 2500, 9000, .002)[:len(k)]
    leg(x, a, 0); leg(x, b, .115, .75)
    return x


def piep(z):
    t = zeit(.13); h = np.minimum(1, t / .003) * np.minimum(1, (.13 - t) / .012)
    return h * (np.sin(2 * np.pi * 1046.5 * t) + .32 * np.sin(2 * np.pi * 3139.5 * t) + .1 * np.sin(2 * np.pi * 5232.5 * t))


def knall_nah(z):
    n = int(1.5 * SR); t = zeit(1.5); r = z.standard_normal(n)
    x = np.zeros(n)
    for bis, st, ab in ((9000, 1.0, .10), (3200, 1.2, .28), (1100, 1.5, .55), (380, 1.6, 1.0)):   # wird dumpfer
        y = band(r, 90, bis); x += st * y / np.sqrt(np.mean(y * y)) * .62 * huelle(n, .0006, ab)
    x += .95 * saettigen(schlag(n, 150, 36, .07, 1.0), 3.5)
    tt = .09 + folge(z, 60, 1.2, 1.7)                                                 # Splitter regnen
    x += koerner(z, n, tt, 1.0 * np.exp(-tt * 2.0) * z.uniform(.2, 1, 60), (700, 4500), (.008, .035))
    return saettigen(x / 2.2, 2.4)


def knall_lang(z):
    """Schwere Sprengung mit langem, tiefem Nachhall. Rueckwuerfe der Haeuser rollen nach."""
    s = 3.8; n = int(s * SR); t = zeit(s)
    r = farbe(z, n, -4.5)
    x = np.zeros(n)
    for ab, st, an, tief in ((0, 1.0, .004, 900), (.13, .55, .02, 520), (.31, .5, .04, 380), (.58, .42, .07, 280), (.97, .33, .12, 220), (1.5, .22, .2, 170)):
        m = n - int(ab * SR); y = band(r[:m] * huelle(m, an, 1.6 + ab * .8), 60, tief * 1.9)
        leg(x, y / np.max(np.abs(y)), ab, st)
    b = schlag(n, 105, 31, .11, 2.4, .003)
    x = 1.7 * x + .8 * b * (1 + .3 * np.sin(2 * np.pi * 3.1 * t))
    k = band(z.standard_normal(n), 300, 4500) * huelle(n, .001, .22); x += .35 * k
    x = saettigen(x / 1.9, 2.6)
    tt = .25 + folge(z, 90, 2.6, 1.4)
    x += band(koerner(z, n, tt, .10 * np.exp(-tt * .9) * z.uniform(.2, 1, 90), (400, 2600), (.01, .05)), None, 3500)
    return x


# ---------------------------------------------------------------- Vorboten
def knarren(z, dauer, raten, kraft, knacke, tiefe):
    """Holz knarrt: es haftet und rutscht. Jeder Rutsch ist ein Stoss auf den Klangkoerper."""
    n = int(dauer * SR); t = np.arange(n) / SR
    stuetz = np.linspace(0, dauer, len(raten))
    f = np.interp(t, stuetz, raten)
    f *= 1 + .05 * np.interp(t, np.linspace(0, dauer, 14), z.standard_normal(14))
    ph = np.cumsum(f) / SR
    st = np.flatnonzero(np.diff(np.floor(ph)) > 0)
    an = np.zeros(n)
    for i in st:
        m = min(int(.004 * SR), n - i); a = z.uniform(.55, 1)
        an[i:i + m] += a * np.exp(-np.arange(m) / SR / .0007)
        j = i + int(z.uniform(.15, .4) * SR / f[i])                 # Vorrutscher
        if j < n: an[j] += a * .5
    an += .02 * z.standard_normal(n) * np.abs(np.sin(np.pi * ph))
    k = [(285, 1.0, 9), (520, 1.0, 14), (870, .95, 18), (1380, .8, 20), (2140, .55, 20), (3150, .3, 18)]
    x = resonanz(an, [(h / tiefe, a, q) for h, a, q in k])
    huell = np.interp(t, np.array([0, .12, .35, .6, .85, 1]) * dauer, [.15, .75, .55, 1, .7, 0])
    x = x / np.max(np.abs(x)) * huell
    for ab, a in knacke:                                             # Fasern reissen
        y = np.zeros(int(.12 * SR)); g = klick(z, 800, 6500, .003); y[:len(g)] += 1.4 * g
        y += moden(len(y), [(f0 / tiefe, a0, d * .6) for f0, a0, d in HOLZ], z, .1); leg(x, y, ab, a * .5)
    return saettigen(x, kraft)


def knarren_1(z, s=.55): return knarren(z, s, (62, 88, 74), 1.2, (), .82)
def knarren_2(z, s=.95): return knarren(z, s, (44, 72, 96, 58), 1.8, ((.55 * s, .8),), 1.0)
def knarren_3(z, s=1.6): return knarren(z, s, (27, 48, 41, 92, 64, 24), 2.6, ((.31 * s, .8), (.61 * s, 1.2), (.67 * s, .9)), 1.22)


def aechzen(z, dauer, toene, kraft, rau, tief=1.0):
    """Stahl aechzt: ein gestrichener Traeger. Der Ton gleitet durch feste Resonanzen."""
    n = int(dauer * SR); t = np.arange(n) / SR
    f = np.interp(t, np.linspace(0, dauer, len(toene)), toene)
    f = np.convolve(np.pad(f, 2205, 'edge'), np.hanning(4411) / np.hanning(4411).sum(), 'valid')[:n]
    f *= 1 + .012 * np.sin(2 * np.pi * 5.3 * t + z.uniform(0, 6)) + rau * .03 * np.interp(t, np.linspace(0, dauer, 40), z.standard_normal(40))
    ph = 2 * np.pi * np.cumsum(f) / SR
    x = np.zeros(n)
    for v, a in ((1, 1), (2.003, .8), (2.76, .75), (3.98, .6), (5.41, .55), (6.83, .4), (8.94, .3), (11.3, .2), (14.7, .12)):
        w = 1 + .5 * np.interp(t, np.linspace(0, dauer, 12), z.standard_normal(12))    # jeder Teilton lebt
        x += a * w * np.sin(v * ph + z.uniform(0, 6))
    x *= 1 + rau * .6 * band(z.standard_normal(n), None, 60) * 12
    y = .35 * x / np.max(np.abs(x))
    y += resonanz(x, [(238 / tief, 1.0, 11), (415 / tief, 1.1, 14), (690 / tief, .9, 16), (1130 / tief, .8, 20), (1890 / tief, .45, 24)]) / np.max(np.abs(x)) * 1.6
    y *= np.interp(t, np.array([0, .18, .4, .55, .8, 1]) * dauer, [0, .75, .6, 1, .6, 0])
    return saettigen(y / np.max(np.abs(y)), kraft)


def aechzen_1(z, s=.95): return aechzen(z, s, (128, 151, 139), 1.2, .3, .85)
def aechzen_2(z, s=1.45): return aechzen(z, s, (96, 131, 118, 84), 1.9, .6, 1.0)


def aechzen_3(z, s=2.4):
    x = aechzen(z, s, (61, 88, 79, 122, 97, 52), 2.8, 1.0, 1.2); n = len(x)
    y = np.zeros(n)
    for ab, a in ((.39 * s, .5), (.62 * s, .75)): leg(y, moden(n, [(f / 1.5, b, d * .8) for f, b, d in STAHL], z, .02), ab, a * .3)   # Niete springt
    return saettigen(x + y, 1.3)


def knistern(z, dauer, anzahl, form, tiefe_koerner, schluss):
    n = int(dauer * SR)
    ta = folge(z, anzahl, dauer * .8, form)
    x = koerner(z, n, ta, z.uniform(.12, 1, anzahl) ** 1.6, (1300, 5600), (.003, .013))
    tb = folge(z, tiefe_koerner, dauer * .75, form)
    x += koerner(z, n, tb, 1.1 * z.uniform(.4, 1, tiefe_koerner), (420, 1000), (.012, .03))
    if schluss:                                                     # ein tiefer Riss laeuft durch
        ab = dauer * .72; m = n - int(ab * SR)
        y = .9 * schlag(m, 260, 120, .02, .16) + .7 * band(z.standard_normal(m), 500, 5000) * huelle(m, .0005, .09)
        leg(x, y, ab, schluss)
    return saettigen(x / np.max(np.abs(x)), 1.5)


def knistern_1(z, s=.32): return knistern(z, s, 9, 1.0, 1, 0)
def knistern_2(z, s=.65): return knistern(z, s, int(52 * s), .8, 6, .5)
def knistern_3(z, s=1.15): return knistern(z, s, int(83 * s), .6, 16, 1.3)


# ---------------------------------------------------------------- Brueche
def bruch_ziegel(z):
    n = int(.75 * SR); x = np.zeros(n)
    for i, ab in enumerate(np.r_[0, .012, .03, folge(z, 26, .52, 1.4)]):
        leg(x, brocken(z, ZIEGEL, z.uniform(.8, 1.6)), ab, (1.3 if i < 3 else 1.15 * np.exp(-ab * 3.2)))
    r = band(farbe(z, n, -3), 250, 3500); x += 1.1 * r * huelle(n, .001, .42)
    x += .8 * saettigen(schlag(n, 210, 95, .03, .2), 2)
    tt = folge(z, 60, .6, 1.3); x += koerner(z, n, tt, .6 * np.exp(-tt * 2.5) * z.uniform(.2, 1, 60), (1500, 5200), (.003, .012))
    return saettigen(x / 3.4, 2.0)


def bruch_holz(z):
    """Ein Balken splittert: Knall, dann reissen die Fasern einzeln."""
    n = int(.8 * SR); x = np.zeros(n)
    k = klick(z, 600, 7500, .007); x[:len(k)] += 2.4 * k
    x += 1.5 * moden(n, HOLZ, z, .05) + .8 * saettigen(schlag(n, 250, 125, .02, .15), 2)
    for ab in np.r_[.03, .055, folge(z, 20, .55, 1.4)]:
        leg(x, brocken(z, HOLZ, z.uniform(.45, 1.0), .5), ab, 1.7 * np.exp(-ab * 2.6) * z.uniform(.4, 1))
    tt = folge(z, 70, .6, 1.3)
    x += koerner(z, n, tt, 1.3 * np.exp(-tt * 2.6) * z.uniform(.2, 1, 70), (1100, 5200), (.002, .009))
    return saettigen(x / 3, 1.8)


def bruch_beton(z):
    """Dumpfes Bersten, Mahlen, und ein Bewehrungsstab, der kurz singt."""
    n = int(.95 * SR)
    x = .95 * saettigen(schlag(n, 150, 62, .04, .4), 2.8)
    r = farbe(z, n, -3); g = np.zeros(n)
    for ab in np.r_[0, .02, folge(z, 26, .6, 1.4)]:                  # Mahlen in Stoessen
        m = int(.09 * SR); leg(g, huelle(m, .001, .07), ab, np.exp(-ab * 2.4) * z.uniform(.4, 1))
    x += 2.0 * band(r, 130, 2400) * g
    for ab in folge(z, 9, .5, 1.3): leg(x, brocken(z, BETON, z.uniform(1, 1.7)), ab, 1.6 * np.exp(-ab * 2.5))
    x += .13 * moden(n, [(742, 1, .5), (1190, .8, .4), (2077, .5, .3)], z, .02) * np.minimum(1, zeit(.95)[:n] / .02)
    return saettigen(x / 3, 1.5)


def bruch_glas(z):
    n = int(.9 * SR); x = np.zeros(n)
    k = klick(z, 2500, 12000, .006); x[:len(k)] += 1.3 * k
    x += .6 * moden(n, [(880, 1, .05), (1510, .8, .06)], z)          # die Scheibe selbst
    for ab in np.r_[0, 0, .008, .02, folge(z, 34, .6, 1.5)]:
        f = np.exp(z.uniform(np.log(1900), np.log(8200)))
        leg(x, moden(int(.35 * SR), [(f, 1, z.uniform(.06, .3)), (f * 1.52, .5, .12), (f * 2.31, .3, .07)], z), ab,
            .75 * np.exp(-ab * 3) * z.uniform(.25, 1))
    x += .5 * band(z.standard_normal(n), 3000, 11000) * huelle(n, .001, .16)
    return saettigen(x / 3, 1.4)


# ---------------------------------------------------------------- Aufprall, Schutt, Dauertoene
def aufprall(z, dauer, von, bis, fall, ab, dunkel, stuecke, kraft):
    n = int(dauer * SR)
    x = 1.0 * saettigen(schlag(n, von, bis, fall, ab), kraft)
    r = farbe(z, n, -4); x += 1.9 * band(r, 110, dunkel * 1.6) * huelle(n, .0015, ab * .8)
    k = klick(z, 400, 4000, .006); x[:len(k)] += 1.8 * k
    for t in folge(z, stuecke, dauer * .62, 1.3):
        s = ZIEGEL if z.random() < .6 else BETON
        leg(x, brocken(z, s, z.uniform(1.1, 2.4)), t + .01, 1.0 * np.exp(-t * 3 / dauer) * z.uniform(.3, 1))
    return saettigen(x / 2.8, 1.5)


def aufprall_klein(z): return aufprall(z, .4, 230, 105, .02, .22, 1500, 5, 1.8)
def aufprall_mittel(z): return aufprall(z, .95, 165, 58, .045, .6, 1000, 14, 2.8)
def aufprall_gross(z):
    x = aufprall(z, 2.2, 125, 34, .1, 1.7, 620, 34, 4.0); n = len(x); y = band(farbe(z, n, -5), 70, 420)
    return saettigen(x + .5 * y / np.max(np.abs(y)) * huelle(n, .12, 2.4), 1.4)


def rieseln(z):
    n = int(1.9 * SR); a = 210; t = folge(z, a, 1.7, 1.35)
    x = koerner(z, n, t, np.exp(-t * 1.5) * z.uniform(.1, 1, a) ** 1.5, (1100, 5200), (.004, .018))
    t = folge(z, 22, 1.4, 1.3); x += koerner(z, n, t, 1.0 * np.exp(-t * 1.4) * z.uniform(.3, 1, 22), (380, 900), (.015, .035))
    x += .10 * band(z.standard_normal(n), 1500, 6000) * huelle(n, .05, 1.8)
    return saettigen(x / np.max(np.abs(x)), 1.6)


def rieseln_kreis(z, s=.55):
    """Fuer das SNES: gleichmaessiges Rieseln als Schleife, das Ausklingen macht die Huellkurve."""
    n = int(s * SR); m = 3 * n; t = np.sort(z.uniform(0, s, 70)); st = z.uniform(.15, 1, 70) ** 1.5
    x = koerner(z, m, t, st, (900, 4300), (.004, .018)) + koerner(z, m, z.uniform(0, s, 9), z.uniform(.4, .9, 9), (380, 900), (.015, .035))
    return x[:n] + x[n:2 * n] + x[2 * n:]


def staub(z, s=2.0):
    """Staubwolke: tiefes Rauschen, das waelzt. Schleife ohne Naht."""
    n = int(s * SR); t = np.arange(n) / SR
    x = ring_filter(z.standard_normal(n), lambda f: glocke(f, 95, 1.0) + .55 * glocke(f, 260, .8) + .12 * glocke(f, 900, .8))
    x /= np.sqrt(np.mean(x * x))
    w = 1 + .28 * np.sin(2 * np.pi * 2 * t / s + 1) + .2 * np.sin(2 * np.pi * 3 * t / s) + .12 * np.sin(2 * np.pi * 7 * t / s + 2)
    return saettigen(x * w / 3, 1.5)


def feuer(z, s=2.0):
    n = int(s * SR); t = np.arange(n) / SR
    x = ring_filter(z.standard_normal(n), lambda f: glocke(f, 210, .9) + .35 * glocke(f, 750, .9)); x /= np.sqrt(np.mean(x * x))
    fl = ring_filter(z.standard_normal(n), lambda f: glocke(f, 8, .7)); fl /= np.max(np.abs(fl))
    x *= .16 * (1 + .75 * fl)
    k = int(26 * s); y = koerner(z, 2 * n, z.uniform(0, s, k), z.uniform(.1, 1, k) ** 2.2, (900, 4600), (.003, .012))
    y += koerner(z, 2 * n, z.uniform(0, s, 5), z.uniform(.4, .8, 5), (350, 800), (.01, .025))
    return saettigen(x + .5 * (y[:n] + y[n:]), 1.4)


# ---------------------------------------------------------------- Bedienung
def menue_wahl(z):
    n = int(.07 * SR); return moden(n, [(740, 1, .05), (1990, .35, .02)]) + .15 * moden(n, [(3900, 1, .008)])


def menue_ok(z):
    x = np.zeros(int(.26 * SR)); g = lambda f: moden(int(.2 * SR), [(f, 1, .16), (f * 3.98, .3, .05), (f * 9.1, .08, .015)])
    leg(x, g(440), 0, .8); leg(x, g(587.33), .065); return x


def stern(z):
    x = np.zeros(int(.75 * SR))
    for i, f in enumerate((1174.66, 1760, 2349.32)):
        leg(x, moden(int(.6 * SR), [(f, 1, .55), (f * 2.0, .3, .3), (f * 2.76, .3, .16), (f * 5.4, .1, .05)]), .045 * i, .7 + .15 * i)
    return x


#  Name            an, aus (s)  Schleife
KLAENGE = {n: (a, b, s) for n, a, b, s in (
    ('hammer_ziegel', .0003, .06, 0), ('hammer_holz', .0003, .06, 0), ('hammer_beton', .0003, .06, 0),
    ('kanone', .0003, .25, 0), ('ladung', .0003, .03, 0), ('piep', .001, .005, 0),
    ('knall_nah', .0003, .35, 0), ('knall_lang', .0005, .8, 0),
    ('knarren_1', .004, .06, 0), ('knarren_2', .004, .08, 0), ('knarren_3', .004, .12, 0),
    ('aechzen_1', .01, .1, 0), ('aechzen_2', .01, .15, 0), ('aechzen_3', .01, .25, 0),
    ('knistern_1', .0003, .04, 0), ('knistern_2', .0003, .08, 0), ('knistern_3', .0003, .12, 0),
    ('bruch_ziegel', .0003, .12, 0), ('bruch_holz', .0003, .12, 0), ('bruch_beton', .0003, .2, 0), ('bruch_glas', .0003, .15, 0),
    ('aufprall_klein', .0003, .08, 0), ('aufprall_mittel', .0003, .2, 0), ('aufprall_gross', .0003, .5, 0),
    ('rieseln', .001, .3, 0), ('staub', 0, 0, 1), ('feuer', 0, 0, 1),
    ('menue_wahl', .0005, .01, 0), ('menue_ok', .0005, .04, 0), ('stern', .0005, .12, 0))}


def baue(name, fassung=0, dauer=None):
    """dauer: nur fuer Schleifen und Vorboten, erzeugt eine von vornherein kuerzere Fassung (SNES)."""
    an, aus, schleife = KLAENGE[name]
    z = np.random.default_rng(zlib.crc32(name.encode()) + 7919 * fassung)
    x = globals()[name](z, dauer) if dauer else globals()[name](z)
    if schleife: return norm(ruhiger_anfang(x))
    r = np.sqrt(np.convolve(x * x, np.ones(441) / 441, 'same')); still = np.flatnonzero(r > .0025 * r.max())[-1]
    x = x[:min(len(x), still + int(aus * SR * .5))]                  # stilles Ende abschneiden
    return norm(raender(norm(x), an, aus))
