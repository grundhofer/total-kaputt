"""Welt, Texturen, Licht: gemeinsame Grundlage fuer Kacheln, Stempel und Vorschau. Reines Python.

Achsen im Bildgitter: x nach rechts unten, d nach links unten (vorn), h nach oben.
Adresse einer Zelle = h*256 + d*16 + x. Rand x=0 und d=0 ist Sperrwand (0xff).
Zellbyte = Art (1..30) | Riss (0..3) << 5 | lose << 7.  0 = Luft. Bei Schutt steht statt des Risses der Stoff: 0, 1 Ziegel, 2 Beton, 3 Holz.
"""
N, HH = 16, 10
(LUFT, ZIEGEL, ZIEGEL2, ZIEGEL3, F_OL, F_OR, F_UL, F_UR, TUER, BETON, SIMS, HOLZ, HOLZ2, DACH, ATTIKA, KAMIN,
 SCHUTT, SCHUTT2, SCHUTT3, PUTZ, PUTZ2, P_FO, P_FU, P_DACH, P_SIMS, INNEN, SCHRANK, SOFA, MARKISE, LADEN, KLIMA) = range(31)
NAMEN = 'LUFT ZIEGEL ZIEGEL2 ZIEGEL3 F_OL F_OR F_UL F_UR TUER BETON SIMS HOLZ HOLZ2 DACH ATTIKA KAMIN SCHUTT SCHUTT2 SCHUTT3 PUTZ PUTZ2 P_FO P_FU P_DACH P_SIMS INNEN SCHRANK SOFA MARKISE LADEN KLIMA'.split()
SEITE_KLASSE7 = {PUTZ, PUTZ2, P_FO, P_FU, P_DACH, P_SIMS, MARKISE}      # nehmen Palette 7

def idx(x, d, h): return h * 256 + d * 16 + x

def rnd(*a):
    h = 1469598103
    for v in a:
        h = ((h ^ (v & 255)) * 16777619) & 0xffffffff
        h ^= h >> 15
    return (h >> 7) & 255

# ---------------------------------------------------------------- Farben
SONNE = [(0,0,0), (92,36,32), (140,56,42), (186,80,52), (222,116,70), (250,168,108),     # 1-5 Ziegel
         (84,50,30), (132,84,44), (182,124,66), (228,178,108),                            # 6-9 Holz
         (84,82,96), (132,130,140), (186,180,176), (230,222,204),                          # 10-13 Grau
         (30,24,40), (255,246,214)]                                                        # dunkel, hell
def misch(c, m, a=(0, 0, 0)): return tuple(min(255, max(0, int(v * k + z))) for v, k, z in zip(c, m, a))
PAL = [None] * 8
PAL[1] = SONNE
PAL[2] = [misch(c, (.46, .44, .62), (8, 6, 26)) for c in SONNE]
PAL[3] = [misch(c, (1.15, .72, .40), (62, 22, 0)) for c in SONNE]
PAL[4] = [(0,0,0), (70,66,116), (88,80,130), (110,96,144), (138,114,158), (172,138,168),   # Ferne: 1-5 Haeuser
          (58,72,104), (70,90,112), (88,112,120), (118,138,132),                            # 6-9 Baeume, Wiese
          (112,92,150), (140,108,158), (176,128,162), (208,152,164),                        # 10-13 Skyline, Dunst
          (52,48,92), (255,214,130)]                                                        # Fenster dunkel / erleuchtet
PAL[5] = [misch(c, (.66, .62, .70), (4, 4, 14)) for c in SONNE]
PAL[6] = [misch(c, (.72, .62, .60), (8, 2, 6)) for c in SONNE]
for k, f in zip(range(10, 14), ((36,70,74), (56,104,100), (88,142,126), (136,186,156))): PAL[5][k] = f     # Tapete gruen
for k, f in zip(range(10, 14), ((98,52,62), (146,84,78), (192,124,94), (232,172,122))): PAL[6][k] = f      # Tapete rosa-ocker
PAL[5][15] = (206,230,196); PAL[6][15] = (255,214,160)
PAL[7] = list(SONNE)
for k, f in zip(range(1, 6), ((84,68,84), (128,104,96), (182,150,104), (224,194,130), (250,228,168))): PAL[7][k] = f   # Putz
for k, f in zip(range(6, 10), ((34,62,48), (56,96,52), (92,138,58), (142,180,80))): PAL[7][k] = f          # Gruen
for k, f in zip(range(10, 14), ((92,40,52), (150,58,56), (206,92,70), (240,140,96))): PAL[7][k] = f        # Dachziegel, Markise

def dunkler(c):                                                 # eine Stufe im eigenen Verlauf
    return c if c in (0, 1, 6, 10, 14) else 12 if c == 15 else c - 1
def heller(c):
    return c if c in (0, 5, 9, 15) else 15 if c == 13 else 10 if c == 14 else c + 1

# ---------------------------------------------------------------- Texturen
OBEN, LINKS, RECHTS = 0, 1, 2
def mauer(var, u, v, basis=3):
    """Ziegelverband: 2 Lagen zu 4 Pixeln, Laeufer 8 lang, zweite Lage versetzt"""
    lage = v // 4; q = (u + (4 if lage else 0)) % 8
    if v % 4 == 3: return basis - 1
    if q == 7: return basis - 1
    stein = rnd(var, lage, (u + (4 if lage else 0)) // 8, 77)
    c = basis + (1 if stein > 170 else -1 if stein < 40 else 0)
    if v % 4 == 0 and q < 6: c += 1
    return max(1, min(5, c))

def tex(a, riss, fl, f1, f2, drin, sonne, u, v, halb=0):
    """-> Farbnummer. fl: Flaeche; u,v 0..7; f1, f2: Kantenmerkmale je Dreieckshaelfte (siehe kachel)"""
    r = rnd(a, fl, u, v); seite = fl != OBEN
    if drin and seite and a in (ZIEGEL, ZIEGEL2, ZIEGEL3, F_OL, F_OR, INNEN, LADEN, MARKISE, TUER, BETON, PUTZ, PUTZ2, P_SIMS):
        # Tapete mit Streifen, Fussleiste
        c = 12 if u % 4 in (1, 2) else 11
        if u % 4 == 1 and v % 4 == 1: c = 13
        if v == 7: c = 7
        if fl == RECHTS: c = dunkler(c)
        if sonne: c = heller(c)
    elif a in (ZIEGEL, ZIEGEL2, ZIEGEL3):
        c = mauer(a, u, v) if seite else [3, 3, 4, 2][r & 3] if (u + a) % 4 else 2
    elif a in (F_OL, F_OR, F_UL, F_UR):
        if not seite: c = 12
        else:
            q = u if a in (F_OL, F_UL) else 7 - u               # 0 = aussen
            oben = a in (F_OL, F_OR)
            if q == 0: c = 2
            elif q == 1: c = 13
            elif oben and v < 2: c = 13 if v else 12
            elif not oben and v == 7: c = 13
            elif not oben and v == 6: c = 12
            elif q == 7: c = 12
            elif oben and v == 7: c = 12
            else:
                s = (u + v + (8 if a in (F_OR, F_UR) else 0) + (8 if not oben else 0)) % 16
                c = 14 if s not in (3, 4, 9) else 11
                if oben and v < 4 and s in (3, 4): c = 15
            if riss and 1 < q < 7 and 1 < v < 7:                # Scheibe gesprungen / weg
                if riss == 1: c = 15 if (u * 3 + v * 5) % 7 == 0 else c
                else: c = 14 if (u + v * 2) % 9 else 13
    elif a == TUER:
        c = 8 if u not in (0, 7) else 6
        if v in (1, 5): c = 7
        if u == 5 and v == 3: c = 15
        if not seite: c = 8
    elif a == LADEN:
        if not seite: c = 12
        else:
            s = (u + v * 2) % 16
            c = 12 if v == 7 or u == 0 else 15 if s in (4, 5) else 11 if s in (6, 9) else 14
            if riss: c = 14 if (u * 3 + v) % 5 else 13
    elif a == MARKISE:
        c = (13 if u % 4 < 2 else 5) if v < 5 else (12 if u % 4 < 2 else 4) if v < 7 else 14
        if v == 0: c = 15
        if not seite: c = 13 if u % 4 < 2 else 5
    elif a in (BETON, SIMS):
        c = 12 + (r < 26) - (r > 225)
        if seite and a == SIMS: c = 13 if v < 2 else 12 if v < 3 else (11 if u % 4 < 2 else 10) if v < 5 else 12
        elif seite: c = 13 if v == 0 else 11 if v >= 6 else c
    elif a in (HOLZ, HOLZ2):
        if fl == OBEN: c = 6 if v % 4 == 3 else (8 if (v // 4 + a) & 1 else 9) - (r > 215) if u != (3 if v > 3 else 7) else 7
        else: c = 8 - (v % 4 == 3) - (r > 210) + (v == 0)
    elif a == DACH:
        c = (11 + (r < 60) - (r > 200)) if fl == OBEN else 11 - (v > 5)
        if fl == OBEN and u == 7: c = dunkler(c)
    elif a == ATTIKA:
        c = (13 if (u + v) & 3 else 12) if fl == OBEN else 13 if v < 2 else 11 if v == 2 else mauer(a, u, v)
    elif a == KAMIN:
        c = (14 if 1 < u < 6 and 1 < v < 6 else 12) if fl == OBEN else 12 if v == 0 else mauer(a, u, v, 2)
    elif a == KLIMA:
        c = 12 if fl == OBEN else 11 if v % 2 or u in (0, 7) else 10
        if fl == OBEN and (u - 3.5) ** 2 + (v - 3.5) ** 2 < 8: c = 14 if (u + v) & 1 else 10
    elif a in (PUTZ, PUTZ2):
        c = (4 if a == PUTZ else 4) - (r > 222) + (r < 14)
        if seite and v == 7: c = 3
    elif a in (P_FO, P_FU):
        if not seite: c = 4
        elif u in (0, 7): c = 4
        elif u in (1, 6): c = 7 if v % 2 else 8                 # gruene Laeden
        elif a == P_FU and v > 5: c = 5 if v == 6 else 3
        elif a == P_FO and v < 2: c = 5 if v else 4
        else: c = 14 if (u + v) % 5 else 1
        if riss and 1 < u < 6: c = 14
    elif a == P_DACH:
        if fl == OBEN: c = (12 if u % 4 < 2 else 11) if v % 4 != 3 else 10
        else: c = 13 if v < 2 else 11 if u % 2 else 12 if v < 5 else 10
    elif a == P_SIMS: c = 5 if v < 3 and seite else 4
    elif a == INNEN:
        c = 12 + (r < 30) - (r > 230) if not seite else 12 - (v == 7)
    elif a == SCHRANK:
        c = 8 if fl == OBEN else 6 if u in (0, 7) or v == 7 else 7 if u == 3 else 9 if v == 0 else 8
        if seite and v == 4 and u in (2, 4): c = 15
    elif a == SOFA:
        c = 4 if fl == OBEN else 3
        if fl == OBEN and (u == 0 or v == 0): c = 5
        if seite and v == 0: c = 5
        if seite and v > 5: c = 6
        if seite and u in (0, 7): c = 2
    else: c = 11
    # Kanten
    if fl == OBEN:
        if f1 and a < SCHUTT and (v if halb else u) < 2: c = dunkler(dunkler(c)) if (v if halb else u) == 0 else dunkler(c)
        if f2 and a not in (SCHUTT, SCHUTT2, SCHUTT3) and (u if halb else v) == 7: c = heller(c) if riss < 2 else 14
        if riss and f2 and (u if halb else v) == 6 and (rnd(u, v, a) & 1): c = dunkler(c)
    else:
        if halb == 0:                                           # obere Haelfte: Oberkante, aeussere Seitenkante
            if f1 and v == 0 and a < SCHUTT: c = heller(c)
            if f2 and riss and u <= (1, 2, 0, 1, 2, 1, 0, 2)[v]: c = (3, 11, 2, 11)[v & 3]
        else:
            if f1 and v >= 6: c = dunkler(dunkler(c)) if v == 7 else dunkler(c)
            if f2 and riss and u >= 7 - (1, 0, 2, 1, 0, 2, 1, 1)[v]: c = (2, 10, 3, 14)[v & 3]
            elif f2 and u == 7 and a < SCHUTT: c = heller(c)
    # Risse
    if riss and a not in (SCHUTT, SCHUTT2, SCHUTT3, F_OL, F_OR, F_UL, F_UR, LADEN, P_FO, P_FU):
        weg = (3, 4, 4, 5, 4, 3, 2, 3); quer = (5, 5, 4, 4, 3, 2, 2, 1)
        if u == weg[(v + a) & 7] and (riss > 1 or v < 6): c = dunkler(dunkler(c)) if riss < 3 else 14
        elif riss >= 2 and v == quer[(u + a * 3) & 7] and u > 2: c = dunkler(dunkler(c))
        elif riss >= 2 and u == weg[(v + a) & 7] + 1 and seite: c = heller(c)
        elif riss == 3 and rnd(a, fl, u // 3, v // 3, 9) < 90:
            c = {PUTZ: 11, PUTZ2: 11, HOLZ: 6, HOLZ2: 6, BETON: 11, SIMS: 11, DACH: 10}.get(a, 2 if not drin else 3)
            if v % 3 == 2: c = dunkler(c)
    return c

# Dreiecksarten: 0 oben links, 1 oben rechts, 2 links A, 3 links B, 4 rechts A, 5 rechts B (A = obere Haelfte)
def punkte(art):
    """-> [(pixel, u, v)] der Kachel fuer diese Dreiecksart"""
    p = []
    for py in range(8):
        for px in range(8):
            if art < 2:
                X = px + .5 - (0 if art else 8); Y = py + .5
                a = (X / 8 + Y / 4) / 2; b = (Y / 4 - X / 8) / 2
                if 0 <= a < 1 and 0 <= b < 1: p.append((py * 8 + px, int(a * 8), int(b * 8)))
            else:
                X = px if art < 4 else 7 - px
                Y = py + .5 + (4 if art & 1 else 0); yy = Y - (X + .5) / 2
                if 0 <= yy < 8 and (yy < 8 - (X + .5)) == (not art & 1): p.append((py * 8 + px, X, int(yy)))
    return p
PUNKTE = [punkte(i) for i in range(6)]

import schutt
def kachel(a, riss, art, f1, f2, drin, sonne):
    """-> (64 Farbnummern, Palette)
    f1/f2: oben links: hoeherer Block bei x-1 / Kante zu d+1 frei; oben rechts: hoeherer bei d-1 / Kante zu x+1 frei
           Seite A: nichts darueber / aeusserer Nachbar fehlt; Seite B: Block oder Boden davor unten / innerer Nachbar fehlt"""
    fl = OBEN if art < 2 else LINKS if art < 4 else RECHTS
    k7 = a in SEITE_KLASSE7
    if fl == RECHTS and not drin: sonne = 0
    t = [0] * 64
    if a in (SCHUTT, SCHUTT2, SCHUTT3):
        for p, u, v in PUNKTE[art]:
            c = schutt.BILDER[riss * 3 + a - SCHUTT][(p >> 3) + (0, 0, 4, 8, 4, 8)[art]][(p & 7) + (0, 8, 0, 0, 8, 8)[art]]
            t[p] = dunkler(c) if art in (3, 5) and p >> 3 > 3 else c
        return bytes(t), 3 if drin == 3 else 1 if sonne else 2
    for p, u, v in PUNKTE[art]:
        c = tex(a, riss, fl if drin else min(fl, 1), f1, f2, drin, sonne, u, v, art & 1)
        if k7 and not drin and not sonne: c = dunkler(c)
        t[p] = c
    if drin == 3: pal = 3
    elif drin: pal = 4 + drin
    elif k7: pal = 7
    else: pal = 1 if sonne else 2
    return bytes(t), pal

# ---------------------------------------------------------------- Strahlen (Vergleichsrechnung)
def folge(c, s):
    """Zellen auf dem Strahl des Dreiecks (Spalte c, Halbzeile s), von vorn nach hinten: (x, d, h, art).
    Ende mit h = -1 und art = 6 (Boden)."""
    L = (c + s) % 2 != 0; k = c + 1 if L else c
    x0 = (s + 2 + k) // 2; d0 = (s + 2 - k) // 2
    for h in range(HH - 1, -1, -1):
        if L: yield from ((x0+h, d0+h, h, 0), (x0+h-1, d0+h, h, 4), (x0+h-1, d0+h-1, h, 3))
        else: yield from ((x0+h, d0+h, h, 1), (x0+h, d0+h-1, h, 2), (x0+h-1, d0+h-1, h, 5))
    yield x0 - 1, d0 - 1, -1, 6

SONNENWEG = [256, 255, 511, 527]                                # +h, -x, +h, +d
def besonnt(da, x, d, h):
    """Zelle (Luft) sieht die Sonne? da(x,d,h) -> belegt"""
    k = 0
    while h < HH:
        if da(x, d, h): return 0
        if k & 1 == 0: h += 1
        elif k == 1: x -= 1
        else: d += 1
        k = (k + 1) & 3
    return 1

def himmel(y):
    st = ((0, (30, 40, 108)), (20, (72, 72, 152)), (38, (170, 104, 160)), (54, (244, 144, 126)), (74, (255, 206, 142)), (208, (255, 214, 150)))
    for (y0, a), (y1, b) in zip(st, st[1:]):
        if y <= y1:
            f = (y - y0) / (y1 - y0); return tuple(p * (1 - f) + q * f for p, q in zip(a, b))

TAPETE = {ZIEGEL, ZIEGEL2, ZIEGEL3, F_OL, F_OR, INNEN, LADEN, MARKISE, TUER, BETON, PUTZ, PUTZ2, P_SIMS}
def kanon(a, riss, art, f1, f2, drin, sonne):
    """Ersatzregel: fasst Kombinationen zusammen, die man kaum unterscheidet. Sonst waeren es ueber 2.000 Kacheln."""
    seite = art > 1; schutt = a in (SCHUTT, SCHUTT2, SCHUTT3)
    glut = drin == 3
    if glut: drin = 0; sonne = 1
    if drin and seite and a in TAPETE: a = INNEN                # Tapete haengt nicht vom Stoff dahinter ab
    elif drin and not seite and a in (HOLZ, HOLZ2): sonne = sonne
    elif drin and a not in (SCHRANK, SOFA, HOLZ, HOLZ2): sonne = 0
    if not seite and a in (F_OL, F_OR, F_UL, F_UR, LADEN, TUER, MARKISE, INNEN, KAMIN) and a != KAMIN: a = BETON
    if not seite and a in (ZIEGEL2, ZIEGEL3): a = ZIEGEL
    if schutt: return a, riss, art, 0, 0, 0 if not glut else 3, 1 if glut else sonne      # riss waehlt bei Schutt den Stoff
    if a == ZIEGEL3 and riss: a = ZIEGEL
    if a == HOLZ2 and riss > 1: a = HOLZ
    if a == PUTZ2 and riss: a = PUTZ
    if a in (KAMIN, KLIMA, SCHRANK, SOFA, LADEN, F_OL, F_OR, F_UL, F_UR, P_FO, P_FU, TUER, MARKISE) and riss == 3: riss = 2
    if riss >= 2 and not (seite and art & 1): f1 = 0
    if riss and seite and not art & 1: f1 = 0
    if a in (KLIMA, SCHRANK, SOFA, MARKISE, P_DACH, P_SIMS, TUER, P_FO, P_FU) and riss: f2 = 0; f1 = 0
    return a, riss, art, f1, f2, (3 if glut else drin), sonne
