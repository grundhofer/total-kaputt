#!/usr/bin/env python3
"""Prueft den Rahmen des Spiels, nur mit Tasten: verlieren, nochmal, Tipp, Zug zurueck, Pause, Optionen, Englisch, freies Spiel, aussichtsloser Versuch.
ablauf.py [NAME ...]"""
import json, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level
SP = Path(__file__).resolve().parents[1]; ABL = SP / "build/test"
def verlieren():
    """Level 6: eine Ladung zu wenig, zweimal verloren, Tipp gelesen, dann gewonnen"""
    l = Level(6); l.hin()
    for i in range(2):
        l.ladung((6, 7, 3), l.suche((6, 7, 3))[1], 1, l.suche((6, 7, 3))[2]); l.zuenden(); l.warte(420); l.bild(); l.pruefe("zustand == 8 and erg_gewonnen == 0 and erg_grund == 1 and erg_sterne == 0 and fehlversuche[5] == %d" % (i + 1))
        v = l.vb; l.taste("KREUZ", 2, 0); l.vb = v + 58; l.pruefe("zustand == 6 and n_eingriffe == 0 and gefallen == 0 and kosten == 0 and lad_n == 0 and n_neustart == %d" % (i + 1)); l.vb += 6; l.neu()      # 58 VBlanks nach dem Druck spielbar: unter einer Sekunde
    l.taste("START", 2, 8); l.pruefe("zustand == 7"); l.bild(); l.taste("RUNTER"); l.taste("RUNTER"); l.pruefe("punkt_nr == 2"); l.taste("KREUZ", 2, 8); l.bild(); l.pruefe("tipp_an == 1"); l.taste("KREIS"); l.taste("KREIS", 2, 8); l.pruefe("zustand == 6")
    l.spiele("A"); l.warte(300); l.bild(); l.warte(100); l.bild(); l.warte(190); l.bild(); l.pruefe("zustand == 8 and erg_gewonnen == 1 and erg_sterne & 1"); l.taste("KREIS", 2, 30); l.bild(); l.pruefe("zustand == 4 and level_wahl == 7"); return l
def nachbar():
    """Level 4: alle Ladungen ans Nachbarhaus. Zweimal verloren, dann der Tipp auf der Ergebnistafel und umsehen"""
    l = Level(4); l.hin()
    for i in range(2):
        for x in (6, 8, 10, 12):
            c = (x, 2, 11); k, s, p = l.suche(c); l.dreh(k) if k else None; l.ladung(c, s, 1, l.punkt(c, s) if k else p)
        l.zuenden(); l.warte(30); l.bild(); l.warte(500); l.bild(); l.pruefe("zustand == 8 and erg_gewonnen == 0 and erg_grund == 2 and nachbar_weg > 0"); (l.taste("KREUZ", 2, 30), l.neu()) if not i else None
    l.taste("START", 2, 4); l.pruefe("tipp_an == 1"); l.bild(); l.e.append([l.vb, "L1", 60]); l.warte(34); l.pruefe("zustand == 9"); l.bild(); l.taste("KREUZ", 2, 4); l.pruefe("zustand == 8"); l.taste("KREIS", 2, 30); l.pruefe("zustand == 4"); return l
def zug():
    """Zug zurueck: Hammer, dann gelegte Ladung; Start halten = neu"""
    l = Level(2); l.hin(); c = (2, 1, 1) if (2, 1, 1) in l.bau else l.wege["A"][0][1:4]; k, s, p = l.suche(c); l.dreh(k) if k else None; p = l.punkt(c, s); vor = l.vb; l.lesen.append(l.vb); l.hammer(c, s, True, p); l.warte(20); l.bild(); l.pruefe("kosten == 2 and n_eingriffe == 1"); l.taste("SELECT", 2, 20); l.bild(); l.pruefe("kosten == 0 and gefallen == 0 and stehend_masse == heil_masse")
    l.ladung(c, s, 2, p); l.warte(4); l.pruefe("lad_n == 1"); l.bild(); l.taste("SELECT", 2, 6); l.pruefe("lad_n == 0"); l.taste("SELECT", 2, 6); l.pruefe("meld_text > 0"); l.bild()
    l.nimm(0); l.hammer(c, s, True, p); l.warte(10); l.pruefe("n_eingriffe > 0"); v = l.vb; l.taste("START", 20, 0); l.vb = v + 88; l.pruefe("zustand == 6 and n_eingriffe == 0 and kosten == 0 and n_neustart == 1"); l.vb += 10; l.e.append([l.vb, "R1", 60]); l.warte(20); l.bild(); l.pruefe("n_last[0] > 0"); return l
def optionen():
    """Sprache Englisch, jeder Schalter einmal um, dann Level 1 auf Englisch"""
    l = Level(1); l.vb = 260; l.bild(); l.taste("START", 3, 140); l.taste("HOCH", 2, 6); l.taste("KREUZ", 2, 10); l.pruefe("zustand == 3"); l.bild(); l.taste("RECHTS", 2, 6); l.pruefe("sprache == 1")
    for _ in range(6): l.taste("RUNTER"); l.taste("KREUZ", 2, 3); l.taste("KREUZ", 2, 3)
    l.bild(); l.taste("KREIS", 2, 8); l.bild(); l.pruefe("zustand == 2"); l.taste("RUNTER"); l.taste("KREUZ", 2, 24); l.bild(); l.pruefe("zustand == 4"); l.taste("KREUZ", 2, 60); l.taste("KREIS", 2, 10); l.neu(); l.pruefe("zustand == 6"); l.bild(); l.taste("START", 2, 8); l.bild(); l.pruefe("zustand == 7")
    l.taste("RUNTER"); l.taste("RUNTER"); l.taste("KREUZ", 2, 24); l.pruefe("zustand == 4 and gefallen == 0"); return l
def frei():
    """Freies Spiel: alle drei Werkzeuge, mehr Ladungen als im Level, neu aufbauen, anderes Haus"""
    l = Level(2); l.hin(frei=True); l.pruefe("frei_spiel == 1"); l.bild(); Z = [c for c in ((3, 1, 0), (12, 1, 0), (5, 1, 0), (10, 1, 0), (7, 1, 0), (2, 1, 0), (13, 1, 0), (2, 2, 1), (4, 1, 0), (8, 1, 0), (9, 1, 0), (1, 1, 0), (6, 1, 0)) if c in l.bau and l.bau[c] != 5]
    def an(c): k, s, p = l.suche(c); (l.dreh(k) if k else None); return s, l.punkt(c, s) if k else p
    for x in ((1, 4, 1), (2, 4, 1), (3, 4, 1)): pass
    voll = sorted((c for c in l.bau if c[1] == 1 and c[0] < 16 and c[2] < 4 and l.bau[c] in (1, 2, 3)), key=lambda c: (c[2], c[0])); s, p = an(voll[0]); l.hammer(voll[0], s, False, p); s, p = an(voll[1]); l.kanone(voll[1], s, p); l.warte(20); l.bild(); l.pruefe("n_eingriffe == 2 and vorrat[0] == 28")
    l.bau.pop(voll[1], None); n = 0
    for c in voll[2:]:
        if n == 6 or c not in l.bau: continue
        try: s, p = an(c)
        except SystemExit: continue
        l.ladung(c, s, 1 + n // 2, p); n += 1
    l.warte(4); l.bild(); l.pruefe("lad_n == %d" % n); l.zuenden(); l.warte(40); l.bild(); l.warte(260); l.bild(); l.pruefe("zustand == 6 and n_eingriffe >= 8"); l.taste("START", 2, 8); l.bild(); l.taste("RUNTER"); l.taste("KREUZ", 2, 26); l.pruefe("zustand == 6 and gefallen == 0 and n_eingriffe == 0"); l.bild(); l.taste("START", 2, 8); l.taste("RUNTER"); l.taste("RUNTER"); l.taste("KREUZ", 2, 24); l.pruefe("zustand == 4 and frei_spiel == 1"); return l
def aussichtslos():
    """Level 2: eine Ladung reicht nicht, danach geschieht nichts mehr. Das Ergebnis kommt von selbst, Kreis macht am selben Haus weiter"""
    l = Level(2); l.hin(); c = next(q[1:4] for q in l.wege["A"] if q[0] == "LV_LADUNG"); k, s, p = l.suche(c); l.dreh(k) if k else None; l.ladung(c, s, 1, l.punkt(c, s) if k else p); l.zuenden(); l.warte(1000); l.bild()
    l.pruefe("zustand == 8 and erg_gewonnen == 0 and erg_grund == 1 and erg_offen == 1 and fehlversuche[1] == 1 and kosten == 6"); l.taste("KREIS", 2, 20); l.bild(); l.pruefe("zustand == 6 and fehlversuche[1] == 0 and kosten == 6 and n_eingriffe > 0 and n_neustart == 0")
    h = (3, 1, 2); k, s, p = l.suche(h); l.dreh(k) if k else None; l.hammer(h, s, True, l.punkt(h, s) if k else p); l.warte(20); l.bild(); l.pruefe("zustand == 6 and kosten == 8"); return l
ALLE = {f.__name__: f for f in (verlieren, nachbar, zug, optionen, frei, aussichtslos)}
def lauf(n):
    l = ALLE[n](); l.pruefe("haengt == 0 and verpasst == 0"); a = ABL / f"{n}.json"; l.fertig(a); r = subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(a), "--aus", str(ABL / n), "--frist", "500"], capture_output=True, text=True); e = json.loads((ABL / n / "ergebnis.json").read_text()); w = list(e["werte"].values())[-1]
    return f"{n}: {'FEHLER' if r.returncode else 'gut'} ({len(l.pruefen)} Pruefungen); CPU {w['max_cpu'] / 11289.6:.0f} %, GPU {w['max_gpu'] / 11289.6:.0f} %, verpasst {w['verpasst']}" + ("\n   " + "\n   ".join(e["fehler"] or r.stdout.splitlines()[-3:]) if r.returncode else ""), r.returncode
if __name__ == "__main__":
    ABL.mkdir(parents=True, exist_ok=True); s = 0
    with ThreadPoolExecutor(4) as p:
        for z, c in p.map(lauf, sys.argv[1:] or ALLE): print(z, flush=True); s |= c
    sys.exit(1 if s else 0)
