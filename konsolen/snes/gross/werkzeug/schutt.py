"""Schutt: zwoelf Bilder zu 16x16 (Umriss Sechseck), je drei fuer Ziegel dicht, Ziegel grob, Beton und Holz.
Kleine gedrehte Quader werden von hinten nach vorn gezeichnet, Licht von links oben. Farben sind Nummern der Palette 1."""
import math, random
ZIEGEL, BETON, HOLZ, RAHMEN = range(4)
STUFEN = {ZIEGEL: (1, 2, 3, 4, 5), BETON: (10, 10, 11, 12, 13), HOLZ: (6, 6, 7, 8, 9), RAHMEN: (10, 11, 12, 13, 15)}
def dreh(gier, nick, roll):
    cg, sg, cn, sn, cr, sr = math.cos(gier), math.sin(gier), math.cos(nick), math.sin(nick), math.cos(roll), math.sin(roll)
    a = [[cg, -sg, 0], [sg, cg, 0], [0, 0, 1]]; b = [[cn, 0, sn], [0, 1, 0], [-sn, 0, cn]]; c = [[1, 0, 0], [0, cr, -sr], [0, sr, cr]]
    m = lambda p, q: [[sum(p[i][k] * q[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    return m(m(a, b), c)
def proj(v): return 8 * (v[0] - v[1]), 4 * (v[0] + v[1]) - 8 * v[2]
def quader(bild, stoff, mitte, masse, R):
    ax = [[R[r][i] * masse[i] for r in range(3)] for i in range(3)]; mx, my = proj(mitte); mx += 8; my += 8; st = STUFEN[stoff]
    for f in range(6):
        i = f // 2; sg = 1 - 2 * (f & 1); n = [sg * R[r][i] for r in range(3)]
        if sum(n) <= .02: continue
        j, k = [q for q in range(3) if q != i]; pj, pk, pn = proj(ax[j]), proj(ax[k]), proj([sg * q for q in ax[i]]); det = pj[0] * pk[1] - pj[1] * pk[0]
        if abs(det) < .6: continue
        licht = -.41 * n[0] + .41 * n[1] + .82 * n[2]; l = 3 if licht > .72 else 2 if licht > .25 else 1 if licht > -.15 else 0
        for y in range(16):
            for x in range(16):
                X, Y = x + .5 - mx - pn[0] / 2, y + .5 - my - pn[1] / 2
                a = (X * pk[1] - Y * pk[0]) / det; b = (pj[0] * Y - pj[1] * X) / det
                if not (-.5 <= a < .5 and -.5 <= b < .5): continue
                u, v = (a + .5) * masse[j] * 8, (b + .5) * masse[k] * 8; c = l
                if stoff == ZIEGEL and max(masse) > .55:            # Mauerstueck: Fugen bleiben sichtbar
                    if v % 3 > 2.1 or (u + (4 if int(v / 3) & 1 else 0)) % 7 > 6.2: c -= 1
                    elif int(u / 7) + int(v / 3) & 1: c += 1
                elif stoff == HOLZ and v % 3 > 2: c -= 1
                elif stoff == BETON and (int(u) * 7 + int(v) * 5) % 11 == 0: c -= 1
                if a < -.5 + .9 / max(masse[j] * 8, 1) and l > 1: c += 1
                bild[y][x] = st[max(0, min(4, c))]
def bild(nr):
    art = nr // 3; z = random.Random(nr * 31 + 7); grund = (ZIEGEL, ZIEGEL, BETON, HOLZ)[art]; b = [[STUFEN[grund][0]] * 16 for _ in range(16)]; st = []
    def dazu(stoff, x, d, h, m, g=None, n=None, r=None): st.append((x + d + h, stoff, (x, d, h), m, dreh(g if g is not None else z.uniform(0, 3.1), n if n is not None else z.uniform(-.45, .45), r if r is not None else z.uniform(-.45, .45))))
    for fl in range(3):                                         # Brocken auf den drei sichtbaren Seiten des Wuerfels, versetzt wie Pflaster
        for i, (p, q) in enumerate(((-.3, -.28), (.22, -.32), (-.12, .2), (.36, .22))):
            p += z.uniform(-.07, .07); q += z.uniform(-.07, .07); t = .22 + z.uniform(-.08, .08)
            x, d, h = ((p, q, t), (p, t, q), (t, p, q))[fl]; g = z.choice((.36, .42, .48, .56)); w = z.random()
            stoff = grund if w < (.8, .75, .55, .45)[art] else (BETON, BETON, ZIEGEL, ZIEGEL)[art] if w < .92 else HOLZ
            dazu(stoff, x, d, h, (g * 1.35, g, g * .8))
    if art == 1:                                                # ein grosses Mauerstueck, dazu ein Rahmen oder Balken
        dazu(ZIEGEL, *((-.08, .12, .3), (.12, -.05, .32), (0, .05, .28))[nr % 3], ((.95, .3, .62), (.3, .85, .7), (.8, .62, .3))[nr % 3], (.5, .1, -.4)[nr % 3], (.5, -.25, .35)[nr % 3], (.15, .55, -.3)[nr % 3])
        if nr % 3 == 0: dazu(RAHMEN, .3, .3, .28, (.8, .1, .1), -.6, .3, 0)
    if art == 2:                                                # Platte, gekippt; bei zweien ragt Bewehrung heraus
        dazu(BETON, *((0, .05, .28), (.1, 0, .3), (-.1, .1, .3))[nr % 3], ((1.0, .8, .2), (.75, 1.05, .22), (.9, .5, .3))[nr % 3], (.3, -.2, .8)[nr % 3], (.45, -.3, .1)[nr % 3], (-.2, .4, -.55)[nr % 3])
        if nr % 3: dazu(ZIEGEL, .25, .3, .4, (.7, .05, .05), .4, -.7, 0); dazu(ZIEGEL, .32, .18, .42, (.6, .05, .05), .4, -.6, 0)
    if art == 3:                                                # Balken kreuz und quer
        for i in range(3): dazu(HOLZ, (i - 1) * .2, (1 - i) * .16, .3 + .1 * i, (1.5, .19, .19), ((.3, 1.5, -.5), (.9, -.2, 2.1), (-.7, .5, 1.2))[nr % 3][i], (.25, -.3, .1)[i], 0)
    st.sort(key=lambda q: q[0])
    for i, (_, stoff, m, g, R) in enumerate(st):
        vor = [r[:] for r in b]; quader(b, stoff, m, g, R)
        neu = {(x, y) for y in range(16) for x in range(16) if b[y][x] != vor[y][x]}
        for x, y in neu:                                        # Fuge und Schlagschatten rechts unter jedem Teil
            for dx, dy in ((0, 1), (1, 1)):
                if (x + dx, y + dy) not in neu and x + dx < 16 and y + dy < 16 and i < len(st) - 1: b[y + dy][x + dx] = 14 if dy and not dx else b[y + dy][x + dx]
    return b
BILDER = [bild(i) for i in range(12)]
