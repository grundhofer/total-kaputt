#!/usr/bin/env python3
"""Baut aus Handgriffen einen Ablauf fuer lauf.py: rechnet die Kamera nach und bewegt das Fadenkreuz mit dem Steuerkreuz.
Nur Tasten, keine Eingriffe in den Speicher: so spielt auch ein Mensch. Zellen: x, y (nach oben), z im Raster 24x12x12.
Seiten: 0 links, 1 rechts, 2 vorn, 3 hinten, 4 unten, 5 oben."""
import json, math, re
from pathlib import Path
LV = Path(__file__).resolve().parents[1] / "level/level_ps1.c"
SEITE = [(-.5, 0, 0), (.5, 0, 0), (0, 0, -.5), (0, 0, .5), (0, -.5, 0), (0, .5, 0)]
VARIABLEN = {n: "u32" for n in """bild_nr mess_cpu mess_gpu mess_mal mess_spiel mess_kern max_cpu max_gpu max_mal max_spiel max_cpu_bild max_gpu_bild verpasst verpasst_bild haengt gefallen nachbar_weg n_flaechen n_sicht
 n_frei n_warten n_koerper n_truemmer n_staub n_staub_px n_haufen n_stuecke stueck_groesse stueck_max stueck_kippt erstes_stueck n_eingriffe n_lasten n_treffer n_zerdrueckt n_kippt_frei statik_ticks statik_max koerper_max laden_ticks laden_takte
 heil_masse stehend_masse heil_boden ziel_zelle kosten max_frei zeitlupe summe_cpu summe_gpu zustand uhr punkt_nr level_wahl erg_gewonnen erg_sterne erg_punkte erg_grund frei_spiel sprache zuendungen einsturz still_bilder ohne_koerper n_flieger n_neustart n_klang n_musik
 klang_letzter meld_text hinweis_text tipp_an werkzeug zuendstufe erg_offen band_ab schutt_menge schutt_aussen""".split()} | {"stueck_kx": "s32", "stueck_kz": "s32", "winkel": "s32", "halb_weg": "u32[2]", "schub_x": "s32", "schub_z": "s32", "n_last": "u32[4]", "bau_masse": "u32", "verlauf": "u16[4800]", "zx": "s32", "zy": "s32", "vorrat": "s32[3]", "fehlversuche": "u32[8]", "sterne_": "u32[8]", "lad_n": "s32", "halte": "s32"}
def tempo(n): return 2 if n < 4 else 3 if n < 10 else 5          # wie spiel.c
def halten(d):                                 # so viele Bilder halten, dann einzeln tippen (je 2 Punkte)
    n = s = 0
    while s + tempo(n) <= abs(d): s += tempo(n); n += 1
    return n, (abs(d) - s + 1) // 2, s
class Buch:
    def __init__(s, winkel=-400, abstand=1720, hoehe=330, neig=90, fokus=(0, 0), start=60, kreuz=(160, 120)):
        s.w, s.ab, s.h, s.n, s.f = winkel, abstand, hoehe, neig, fokus; s.vb = start; s.x, s.y = kreuz; s.e = []; s.bilder = []; s.lesen = []; s.werkzeug = 0; s.stufe = 1; s.pruefen = []; s.ziele = []; s.da = [0, 1, 2]
    def kamera(s, w=None):
        a, b = (s.w if w is None else w) * math.tau / 4096, s.n * math.tau / 4096; si, co, ns, nc = math.sin(a), math.cos(a), -math.sin(b), math.cos(b); return [[co, 0, si], [-ns * si, nc, ns * co], [-nc * si, -ns, nc * co]]
    def punkt(s, c, seite, w=None, schub=(0, 0)):
        o = SEITE[seite]; p = [c[0] + .5 + o[0], c[1] + .5 + o[1], c[2] + .5 + o[2]]; frei = [i for i in range(3) if o[i] == 0]; p[frei[0]] += schub[0]; p[frei[1]] += schub[1]; p = [(p[0] - 8) * 64, -p[1] * 64, (p[2] - 6) * 64]
        R = s.kamera(w); q = [p[0] - s.f[0], p[1] + s.h, p[2] - s.f[1]]; x, y, z = (sum(R[i][j] * q[j] for j in range(3)) for i in range(3)); z += s.ab; return 160 + x * 320 / z, 120 + y * 320 / z
    def taste(s, t, bilder=2, pause=2): s.e.append([s.vb, t, bilder * 2]); s.vb += (bilder + pause) * 2
    def warte(s, bilder): s.vb += bilder * 2
    def dreh(s, bilder): s.e.append([s.vb, "L1" if bilder < 0 else "L2", abs(bilder) * 2]); s.vb += abs(bilder) * 2 + 4; s.w += 11 * bilder
    def kreuz(s, X, Y):
        assert 11 < X < 309 and 8 < Y < 230, (X, Y); T = []; ende = s.vb
        for d, ta, achse in ((round(X) - s.x, ("LINKS", "RECHTS"), 0), (round(Y) - s.y, ("HOCH", "RUNTER"), 1)):
            n, k, g = halten(d); v = s.vb; ta = ta[d > 0]; vz = 1 if d > 0 else -1
            if n: T.append([v, ta, n * 2]); v += n * 2 + 2
            for _ in range(k): T.append([v, ta, 2]); v += 4
            if achse: s.y += vz * (g + 2 * k)
            else: s.x += vz * (g + 2 * k)
            ende = max(ende, v)
        s.e += T; s.vb = ende + 4
    def ziel(s, c, seite, punkt=None): s.kreuz(*(punkt or s.punkt(c, seite))); s.ziele.append([s.vb, c[0] + 24 * (c[2] + 12 * c[1])]); s.lesen.append(s.vb)
    def nimm(s, w):
        while s.werkzeug != w:
            s.taste("QUADRAT"); s.werkzeug = (s.werkzeug + 1) % 3
            while s.werkzeug not in s.da: s.werkzeug = (s.werkzeug + 1) % 3
    def hammer(s, c, seite, stark=True, punkt=None): s.nimm(0); s.ziel(c, seite, punkt); s.taste("KREUZ", 14 if stark else 3, 16)
    def kanone(s, c, seite, punkt=None): s.nimm(1); s.ziel(c, seite, punkt); s.taste("KREUZ", 8, 14)
    def ladung(s, c, seite, stufe=1, punkt=None):
        s.nimm(2)
        while s.stufe != stufe: s.taste("DREIECK"); s.stufe = s.stufe % 4 + 1
        s.ziel(c, seite, punkt); s.taste("KREUZ", 2, 3)
    def zuenden(s): s.taste("KREIS", 14, 0)
    def bild(s): s.bilder.append(s.vb); s.lesen.append(s.vb)
    def pruefe(s, wert): s.lesen.append(s.vb); s.pruefen.append({"wert": wert, "bei": s.vb})
    def fertig(s, pfad, **mehr):
        d = dict(dauer=s.vb + 4, eingaben=sorted(s.e), bilder=sorted(set(s.bilder)), lesen=sorted(set(s.lesen)), variablen=VARIABLEN, funktionen=[], pruefen=s.pruefen, **mehr); json.dump(d, open(pfad, "w"), indent=0); return d

# --- Ein Level spielen: Haus aus den Tabellen, Sicht wie zielen() in spiel.c ---
def zahlen(t): return [int(v) if re.fullmatch(r"-?\d+", v) else 0x80 | int(v.split("|")[1]) for v in (x.strip() for x in t.split(","))]
class Level(Buch):
    """Tasten nur wie ein Mensch: Titel, Menue, Levelwahl, dann ein Weg aus level/ (A, B, ...)."""
    def __init__(s, nr, start=60):
        q = LV.read_text(); s.nr = nr; t = [z for z in re.findall(r"^  \{(\d+, \d+, \d+, WEGE.*)\},$", q, re.M)][nr - 1]; v = [x.strip() for x in re.sub(r"WEGE\(\d+, \d\), haus\d+, nachbar\d+, sand\d+, WEG\(\d+\)", "0", t).split(",")]; v = [int(x) for x in v]
        s.hammer_n, s.kanone_n, s.ladung_n, s.zuendungen, _, _, s.prozent, s.sparsam = v[6:14]; sx, sy, sz, w, n, a, bx, by, bz = v[14:23]
        super().__init__(w, a * 64, by * 32, n, (bx * 32 - 512, bz * 32 - 384), start); X, Y = s.punkt((sx, sy, sz), 2); s.x, s.y = math.floor(X), math.floor(Y); s.anfang = (s.w, s.x, s.y); s.da = [i for i, k in enumerate((s.hammer_n, s.kanone_n, s.ladung_n)) if k]; s.werkzeug = s.da[0]
        s.bau = {}
        for name in (f"nachbar{nr}", f"haus{nr}"):
            for k in re.findall(r"\{([^{}]+)\}", re.search(rf"LvKasten {name}\[\] = \{{(.*?)\}};\n", q, re.S)[1]):
                st, x0, x1, y0, y1, z0, z1 = zahlen(k)
                for y in range(y0, y1 + 1):
                    for z in range(z0, z1 + 1):
                        for x in range(x0, x1 + 1):
                            if st & 0x80 and z not in (z0, z1) and x not in (x0, x1): continue
                            s.bau[x, y, z] = st & 0x7f
        s.bau = {k: v for k, v in s.bau.items() if v}; s.heil = dict(s.bau); s.wege = {}
        for m in re.finditer(rf"LvSchritt w{nr}(\w)\[\] = \{{(.*?)\}};\n", q, re.S): s.wege[m[1]] = [(k.split(",")[0].strip(), *(int(x) for x in k.split(",")[1:])) for k in re.findall(r"\{([^{}]+)\}", m[2])]
    def neu(s, im_freien=False): s.w, s.x, s.y = s.anfang; s.bau = dict(s.heil); s.stufe = 1; s.da = [0, 1, 2] if im_freien else s.da; s.werkzeug = s.da[0]
    def strahl(s, X, Y, w=None):
        R = s.kamera(w); r = (X - 160, Y - 120, 320); d = [sum(R[i][j] * r[i] for i in range(3)) for j in range(3)]; T = [-sum(R[0][0:1]) * 0] * 3
        T = [-R[i][0] * s.f[0] + R[i][1] * s.h - R[i][2] * s.f[1] + (s.ab if i == 2 else 0) for i in range(3)]; cam = [-sum(R[i][j] * T[i] for i in range(3)) for j in range(3)]
        p = [cam[0] / 64 + 8, -cam[1] / 64, cam[2] / 64 + 6]; d[1] = -d[1]; g = [math.floor(v) for v in p]; sg = [1 if v > 0 else -1 for v in d]; dt = [1 / abs(v) if abs(v) > 1e-9 else 1e9 for v in d]; t = [((g[i] + 1 - p[i]) if d[i] > 0 else (p[i] - g[i])) * dt[i] for i in range(3)]
        for _ in range(110):
            a = t.index(min(t)); g[a] += sg[a]; t[a] += dt[a]
            if tuple(g) in s.bau: return tuple(g), {0: 0 if sg[0] > 0 else 1, 1: 4 if sg[1] > 0 else 5, 2: 2 if sg[2] > 0 else 3}[a]
            if g[1] < 0 and sg[1] < 0: return None
    def suche(s, c):                           # wenig drehen, dann ein Punkt der Zelle, der auch bei einigen Punkten Abweichung trifft
        for rand in (4, 2, 1):
            for k in sorted(range(-185, 186, 5), key=abs):
                w = s.w + 11 * k; best = None
                for seite in range(6):
                    for a in (0, -.25, .25, -.42, .42):
                        for b in (0, -.25, .25, -.42, .42):
                            X, Y = s.punkt(c, seite, w, (a, b))
                            if not (14 < X < 306 and 12 < Y < 226): continue
                            if all((h := s.strahl(X + i, Y + j, w)) and h[0] == c for i, j in ((0, 0), (rand, 0), (-rand, 0), (0, rand - 1), (0, 1 - rand))):
                                m = abs(X - s.x) + abs(Y - s.y) + 60 * (a != 0) + 60 * (b != 0)
                                if best is None or m < best[0]: best = (m, seite, (X, Y))
                if best: return k, best[1], best[2]
        raise SystemExit(f"Level {s.nr}: Zelle {c} ist aus keiner Richtung zu treffen")
    def hin(s, frei=False):                    # Titel -> Menue -> Levelwahl -> Auftakt abbrechen
        s.vb = max(s.vb, 260); s.taste("START", 3, 140)
        for _ in range(4 if frei else 0): s.taste("RUNTER", 2, 8)
        s.taste("KREUZ", 3, 24)
        for _ in range(s.nr - 1): s.taste("RECHTS", 2, 22)
        s.bild(); s.taste("KREUZ", 3, 60); s.bild(); s.taste("KREIS", 2, 10); s.neu(frei); s.pruefe(f"zustand == 6 and level_wahl == {s.nr} and gefallen == 0 and n_eingriffe == 0")
    def schaden_hin(s):                        # Titel -> Menue -> SCHADEN -> Karte -> Planung. Level 13 und 14
        s.vb = max(s.vb, 260); s.taste("START", 3, 140); s.bild(); s.taste("RUNTER", 2, 8); s.taste("KREUZ", 3, 24)
        for _ in range(s.nr - 13): s.taste("RECHTS", 2, 22)
        s.bild(); s.taste("KREUZ", 3, 30); s.neu()
    def schaden_lege(s, plan):                 # plan: (x, y, z, stufe)
        for x, y, z, st in plan:
            k, seite, p = s.suche((x, y, z)); s.dreh(k) if k else 0; s.nimm(2); s.ziel((x, y, z), seite, p); s.warte(2)      # erst zielen: Dreieck auf einer liegenden Ladung stellt deren Stufe um
            while s.stufe != st: s.taste("DREIECK"); s.stufe = s.stufe % 4 + 1
            s.taste("KREUZ", 2, 3)
    def spiele(s, weg, bilder=False, zufall=None):      # zufall: vor jedem Handgriff bis zu 1 s warten
        for art, x, y, z, _, wert in s.wege[weg]:
            if zufall: s.warte(zufall.randrange(31))
            c = (x, y, z)
            if art == "LV_ZUENDEN": s.warte(4); s.bild(); s.zuenden(); s.bild(); continue
            if art == "LV_RUHE": s.warte(60); continue
            if c not in s.bau: continue
            k, seite, p = s.suche(c)
            if k: s.dreh(k); p = s.punkt(c, seite) if s.strahl(*s.punkt(c, seite)) and s.strahl(*s.punkt(c, seite))[0] == c else p
            if art == "LV_HAMMER":
                for _ in range(wert // 2): s.hammer(c, seite, True, p)
                if {1: 2, 2: 2, 3: 8, 4: 1}[s.bau[c]] <= wert: del s.bau[c]
            elif art == "LV_KANONE":
                s.kanone(c, seite, p); del s.bau[c]
            else: s.ladung(c, seite, wert, p)
            if bilder: s.bild()
