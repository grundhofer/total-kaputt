#!/usr/bin/env python3
"""Der kluge Spieler sucht den billigsten Sieg.   klug.py zw LEVEL x/y/z ...   Zu zweit: gewinnt schon der erste Zug (Ladung) die Runde?
  klug.py eine LEVEL x/y/z[/stufe] ...   Hauptspiel: eine einzige Ladung, je Zelle ein Lauf"""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level
SP = Path(__file__).resolve().parents[1]; ABL = SP / "build/test"; ABL.mkdir(parents=True, exist_ok=True); art, nr = sys.argv[1], int(sys.argv[2])
def lauf(z):
    k = [int(x) for x in z.split("/")]; c = tuple(k[:3]); st = k[3] if len(k) > 3 else 1; l = Level(nr)
    if art == "zw":
        l.vb = 260; l.taste("START", 3, 140); l.taste("RUNTER", 2, 8); l.taste("RUNTER", 2, 8); l.taste("KREUZ", 3, 24)
        for _ in range({1: 0, 2: 1, 4: 2}[nr]): l.taste("RECHTS", 2, 22)
        l.taste("KREUZ", 3, 20); l.neu(True); l.warte(50)
    else: l.hin()
    try: d, seite, p = l.suche(c)
    except SystemExit as e: return f"{z}: nicht zu treffen"
    l.dreh(d) if d else 0; l.ladung(c, seite, st, p); l.zuenden() if art != "zw" else 0
    for _ in range(20): l.warte(60); l.bild()
    l.pruefe("haengt == 0"); n = f"klug_{art}{nr}_{z.replace('/', '-')}"; a = ABL / f"{n}.json"; l.fertig(a); d = json.loads(a.read_text()); d["variablen"] |= {"zw_siege": "u32[2]"}; a.write_text(json.dumps(d))
    subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(a), "--aus", str(ABL / n), "--frist", "500"], capture_output=True, text=True); W = json.loads((ABL / n / "ergebnis.json").read_text())["werte"]; w = list(W.values())[-1]
    return f"{art} {nr} {z}: Zustand {w['zustand']} gefallen {w['gefallen']} % (Ziel {50 if art == 'zw' else l.prozent}) Sterne {w['erg_sterne']} Siege {w['zw_siege']} Nachbar -{w['nachbar_weg']} verpasst {w['verpasst']} CPU {w['max_cpu'] / 11289.6:.0f}"
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 2))) as p:
    for z in p.map(lauf, sys.argv[3:]): print(z, flush=True)
