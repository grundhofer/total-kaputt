#!/usr/bin/env python3
"""Zu zweit nur mit Tasten: abwechselnd Handlungen, bis das Haus faellt.   zuzweit.py LEVEL [--weg A] [--not] [--bilder]   --not: niemand tut etwas, nach 30 s schlaegt der Hammer selbst zu"""
import argparse, json, subprocess, sys
from pathlib import Path
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; p = argparse.ArgumentParser(); p.add_argument("level", type=int); p.add_argument("--weg", default="A"); p.add_argument("--not", dest="not_", action="store_true"); p.add_argument("--partie", action="store_true"); p.add_argument("--zuege", type=int, default=30); a = p.parse_args()
l = Level(a.level); l.vb = 260; l.taste("START", 3, 140); l.taste("RUNTER", 2, 8); l.taste("RUNTER", 2, 8); l.taste("KREUZ", 3, 24)
for _ in range({1: 0, 2: 1, 4: 2}[a.level]): l.taste("RECHTS", 2, 22)
l.bild(); l.taste("KREUZ", 3, 20); l.neu(True); l.bild(); l.warte(50)
if a.not_: l.warte(920); l.bild(); l.pruefe("zustand == 13 and n_eingriffe == 1")
else:
  for runde in range(3 if a.partie else 1):
    if runde: l.taste("KREUZ", 3, 20); l.neu(True); l.warte(50)
    z = [(art, (x, y, c)) for art, x, y, c, _, w in l.wege[a.weg] if art in ("LV_HAMMER", "LV_LADUNG", "LV_KANONE")]; n = 0
    for art, c in (z * 9)[:a.zuege]:
        if c not in l.bau or c[1] > 3: continue
        k, seite, q = l.suche(c); l.dreh(k) if k else 0; l.hammer(c, seite, True, q); l.warte(20); l.bild(); l.warte(110); n += 1
        if sum(1 for t, d in z if d == c): l.bau.pop(c, None)
        if not any(d in l.bau for _, d in z): break
    l.warte(420 if a.partie else 300); l.bild(); l.pruefe(f"haengt == 0 and zustand == 14 and zw_runde == {runde + 1}")
j = SP / "build/test" / f"zuzweit{a.level}{'n' if a.not_ else 'p' if a.partie else ''}.json"; l.fertig(j); d = json.loads(j.read_text()); d["variablen"] |= {"zw_siege": "u32[2]", "zw_runde": "u32"}; j.write_text(json.dumps(d)); o = j.with_suffix(""); subprocess.run(["rm", "-rf", str(o)])
q = subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(j), "--aus", str(o), "--frist", "400"], capture_output=True, text=True); print('\n'.join(z for z in q.stdout.splitlines() if 'VBlank' in z or 'BESTANDEN' in z or 'FEHL' in z)[-600:][-600:], q.stderr[-300:])
aus = q.returncode; w = json.loads((o / "ergebnis.json").read_text())["werte"]; e = w[str(max(map(int, w)))]; print({k: e[k] for k in ("zustand", "gefallen", "n_eingriffe", "zw_siege", "zw_runde", "verpasst", "haengt")}, f"CPU {e['max_cpu'] / 11289.6:.0f} % GPU {e['max_gpu'] / 11289.6:.0f} %")
sys.exit(aus)
