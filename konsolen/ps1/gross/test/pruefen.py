#!/usr/bin/env python3
"""Alle Pruefungen des Spiels: gleiche Tasten wie am Pad, headless, ohne Ton.   pruefen.py [NAME ...] [--rechnen]
Ohne Namen alle. --rechnen: zusaetzlich jeden Kernaufruf auf dem Mac nachrechnen (nachrechnen.py)."""
import json, os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Buch, Level
H = Path(__file__).resolve().parent; SP = H.parent; ABL = SP / "build/test"; L = Level(1); L1 = dict(winkel=L.w, abstand=L.ab, hoehe=L.h, neig=L.n, fokus=L.f, kreuz=(L.x, L.y))
FERTIG = "haengt == 0 and verpasst == 0 and max_cpu < 1128960 and max_gpu < 1128960"
def ruhe(b):                                   # steht von selbst, Lastansicht zeigt das ganze Gewicht am Boden
    b.warte(120); b.bild(); b.pruefe("n_stuecke == 0 and gefallen == 0 and laden_ticks > 0 and abs(heil_boden - bau_masse) * 100 < bau_masse")
    b.e.append([b.vb, "R1", 160]); b.warte(75); b.bild(); b.pruefe("n_last[0] > 1000 and n_last[2] == 0"); b.warte(60); b.pruefe("n_last[0] == 0"); b.bild()
def schwach(b):                                # sechs Loecher an verschiedenen Stellen: es reisst, aber es steht
    for c, s in (((3, 2, 1), 2), ((9, 7, 1), 2), ((12, 1, 1), 2), ((1, 1, 4), 0), ((1, 7, 8), 0), ((6, 8, 1), 2)): b.hammer(c, s)
    b.bild(); b.warte(450); b.e.append([b.vb, "R1", 100]); b.warte(48); b.bild(); b.pruefe("n_eingriffe >= 6 and stueck_max == 0 and gefallen <= 3 and nachbar_weg == 0"); b.warte(20); b.bild()
def eine_seite(b):                             # Erdgeschoss links weg: der linke Teil bricht ab, nach und nach, ohne Vorgabe
    for z in (2, 4, 7, 9): b.ladung((1, 1, z), 0)
    for x in (3, 6): b.ladung((x, 1, 1), 2)
    b.bild(); b.zuenden(); b.warte(5); b.bild()
    for i in range(14):                        # Die rechte Haelfte folgt erst nach rund 27 s. Geprueft wird darum der Verlauf, nicht ein Augenblick mitten in ihrem Fall: zwischen 14 und 24 s liegt links immer deutlich vorn, am Ende nie zurueck
        b.warte(60); b.bild()
        if 6 <= i <= 11: b.pruefe("halb_weg[0] >= 50 and halb_weg[0] >= halb_weg[1] + 20")
    b.pruefe("stueck_max > 80 and stueck_kx < 0 and halb_weg[0] >= 50 and halb_weg[0] > halb_weg[1]")
def alles(b):                                  # zwoelf Ladungen auf einmal, danach acht: der teuerste Fall
    for z in (2, 4, 7, 9): b.ladung((1, 1, z), 0)
    for x in (2, 4, 6, 8, 10, 12, 13): b.ladung((x, 1, 1), 2)
    b.ladung((8, 6, 1), 2); b.bild(); b.zuenden()
    for _ in range(26): b.warte(24); b.bild()
    b.pruefe("gefallen >= 60")
def tisch(b, zellen, seite, soll):
    for c in zellen: b.hammer(c, seite)
    b.bild()
    for _ in range(16): b.warte(24); b.bild()
    b.pruefe("gefallen >= 80 and stueck_max > 250 and " + soll)
def kipp_vorn(b): tisch(b, [(x, 1, z) for x, z in ((5, 2), (6, 2), (5, 3), (6, 3), (9, 2), (10, 2), (9, 3), (10, 3))], 2, "stueck_kz < -90 and nachbar_weg == 0")
def kipp_links(b): b.dreh(-75); tisch(b, [(5, 1, 8), (5, 1, 9), (6, 1, 8), (6, 1, 9), (5, 1, 2), (5, 1, 3), (6, 1, 2), (6, 1, 3)], 0, "stueck_kx < -90 and nachbar_weg == 0")
def kipp_rechts(b):                            # die Falle von Haus 1: Beine rechts weg, es faellt auf den Nachbarn
    b.dreh(60); tisch(b, [(10, 1, 8), (9, 1, 8), (10, 1, 9), (9, 1, 9), (10, 1, 2), (9, 1, 2), (10, 1, 3), (9, 1, 3)], 2, "stueck_kx > 90 and n_treffer > 0")      # der Nachbar reisst, verliert bisher aber keinen Block
def neustart(b):                               # kaputt machen, neu laden, wieder heil
    b.ladung((1, 1, 4), 0); b.zuenden(); b.warte(60); b.pruefe("gefallen > 0"); b.e.append([b.vb, "START", 70]); b.warte(150); b.bild(); b.pruefe("gefallen == 0 and n_stuecke == 0 and n_truemmer == 0 and n_frei > 1300")
def zurueck(b):                                # Zug zurueck, dann anders weiter: der gesicherte Kern muss weiterrechnen wie auf dem Mac
    b.hammer((3, 2, 1), 2); b.warte(40); b.taste("SELECT", 2, 20); b.pruefe("n_eingriffe == 0 and stehend_masse == heil_masse"); b.hammer((9, 2, 1), 2); b.ladung((1, 1, 2), 0); b.zuenden(); b.warte(300); b.bild(); b.pruefe("n_eingriffe == 2 and gefallen > 0")
def ganz(b):                                   # Belastungsprobe mit eigener Fassung -DGANZ, kein Spielverlauf: das ganze Haus als ein Koerper. Es sackt eine Lage tief und bleibt heil, zaehlt also als stehend
    b.warte(40)
    for _ in range(24): b.warte(12); b.bild()
    b.warte(300); b.bild(); b.pruefe("stueck_max > 750 and gefallen < 20")
FAELLE = dict(ruhe=(0, ruhe), schwach=(0, schwach), eine_seite=(0, eine_seite), alles=(0, alles), kipp_vorn=(1, kipp_vorn), kipp_links=(1, kipp_links), kipp_rechts=(1, kipp_rechts), neustart=(0, neustart), zurueck=(0, zurueck), ganz=(2, ganz))
KIPP = dict(kipp_vorn=(0, -1), kipp_links=(-1, 0), kipp_rechts=(1, 0))      # wohin die Bloecke im Mittel zuerst ruecken muessen, sobald es 0,7 Block sind. Danach zerbricht das Haus und kann zurueckpendeln
def lauf(name):
    plan, f = FAELLE[name]; b = Buch(**(L1 if plan == 1 else {})); f(b); b.pruefe(FERTIG if name != "neustart" else "haengt == 0"); a = ABL / f"{name}.json"; b.fertig(a); elf = SP / "build" / ("plan0", "plan1", "ganz")[plan] / "bruchlast.elf"
    r = subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(elf), str(a), "--aus", str(ABL / name), "--frist", "500"], capture_output=True, text=True)
    e = json.loads((ABL / name / "ergebnis.json").read_text()); w = list(e["werte"].values())[-1]; treff = sum(e["werte"][str(v)]["ziel_zelle"] == z for v, z in b.ziele if str(v) in e["werte"])
    v = [w["verlauf"][i:i + 8] for i in range(0, 4800, 8)]; v = [x for x in v if x[0]]; cpu = sorted(x[0] for x in v)
    z = f"{name:12} {'gut' if not r.returncode else 'FEHLER'}  gefallen {w['gefallen']} %, Nachbar -{w['nachbar_weg']}, Treffer {w['n_treffer']}, zerdrueckte Fuesse {w['n_zerdrueckt']}, frei gekippt {w['n_kippt_frei']}, groesstes Stueck {w['stueck_max']} (Richtung {w['stueck_kx']}/{w['stueck_kz']}, liegt im Mittel {w['schub_x'] / 256:.1f}/{w['schub_z'] / 256:.1f} daneben), links -{w['halb_weg'][0]} % rechts -{w['halb_weg'][1]} %, Stuecke {w['n_stuecke']}; CPU hoechstens {w['max_cpu'] / 11289.6:.0f} %, 99 von 100 Bildern unter {cpu[len(cpu) * 99 // 100] * 256 / 11289.6:.0f} %, GPU hoechstens {w['max_gpu'] / 11289.6:.0f} %, verpasst {w['verpasst']}; Fadenkreuz {treff}/{len(b.ziele)}"
    if name in KIPP:
        s = next(((x["schub_x"] / 256, x["schub_z"] / 256) for x in e["werte"].values() if x["schub_x"] ** 2 + x["schub_z"] ** 2 > 180 ** 2), (0, 0)); kx, kz = KIPP[name]; gut = s[0] * kx + s[1] * kz > abs(s[0] * kz) + abs(s[1] * kx); z += f"\n   kippt zuerst um {s[0]:.1f}/{s[1]:.1f} Bloecke: {'gut' if gut else 'FEHLER'}"; r.returncode |= not gut
    if r.returncode: z += "\n   " + "\n   ".join(e["fehler"] or r.stdout.splitlines()[-3:])
    if RECHNEN and plan < 2: q = subprocess.run([sys.executable, str(H / "nachrechnen.py"), str(a), str(plan), "--aus", str(ABL / f"{name}_rechnen")], capture_output=True, text=True); z += "\n   " + (q.stdout or q.stderr[-300:]).strip(); r.returncode |= q.returncode
    return z, r.returncode
if __name__ == "__main__":
    RECHNEN = "--rechnen" in sys.argv; namen = [a for a in sys.argv[1:] if a[0] != "-"] or list(FAELLE); ABL.mkdir(parents=True, exist_ok=True)
    for f, z in ({"plan0": "-DPLAN=0", "plan1": "-DPLAN=1", "ganz": "-DGANZ -DPLAN=0"} | ({"prot0": "-DPROTOKOLL -DPLAN=0 -O2", "prot1": "-DPROTOKOLL -DPLAN=1 -O2"} if RECHNEN else {})).items(): os.environ.get("OHNE_BAU") or subprocess.run(["make", "-s", "-C", str(SP), f"FASSUNG={f}", f"ZUSATZ={z}"], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    s = 0
    with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 3))) as p:
        for z, c in p.map(lauf, namen): print(z, flush=True); s |= c
    print("ALLES GUT" if not s else "NICHT BESTANDEN"); sys.exit(1 if s else 0)
