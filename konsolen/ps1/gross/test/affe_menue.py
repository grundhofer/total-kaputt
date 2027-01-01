#!/usr/bin/env python3
"""Zufaellige Tasten im normalen ROM, vom Titel an: Menues, Levelwahl, Spiel, Pause.   affe_menue.py [SAAT] [ANZAHL]"""
import json, os, random, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import VARIABLEN
SP = Path(__file__).resolve().parents[1]; ABL = SP / "build/test"; s0, n = (int(x) for x in (sys.argv[1:] + ["1", "4"][len(sys.argv) - 1:])[:2])
def lauf(s):
    r = random.Random(s); t = 260; e = []
    while t < 7000:
        w = r.random(); k = "START" if w < .05 else "SELECT" if w < .1 else r.choice(("L1", "L2", "R1", "R2")) if w < .2 else "KREIS" if w < .3 else "QUADRAT" if w < .36 else "DREIECK" if w < .4 else "KREUZ" if w < .7 else r.choice(("LINKS", "RECHTS", "HOCH", "RUNTER")); d = r.choice((4, 6, 24, 40)); e.append([t, k, d]); t += d + r.choice((2, 6, 30))
    a = ABL / f"menue{s}.json"; a.write_text(json.dumps(dict(dauer=7060, eingaben=e, bilder=[7050], lesen=list(range(300, 7060, 150)), variablen={k: v for k, v in VARIABLEN.items() if k != "verlauf"}, funktionen=[], pruefen=[{"wert": "haengt == 0 and verpasst == 0", "bei": 7050}])))
    q = subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(a), "--aus", str(ABL / f"menue{s}"), "--frist", "500"], capture_output=True, text=True); W = list(json.loads((ABL / f"menue{s}/ergebnis.json").read_text())["werte"].values()); w = W[-1]
    return s, q.returncode, sorted({x["zustand"] for x in W}), sorted({x["level_wahl"] for x in W}), w
ABL.mkdir(parents=True, exist_ok=True); S = 0
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 4))) as p:
    for s, c, z, l, w in p.map(lauf, range(s0, s0 + n)): S |= c; print(f"Saat {s}: {'gut' if not c else 'FEHLER'}, Zustaende {z}, Level {l}, Neustarts {w['n_neustart']}, haengt {w['haengt']}, verpasst {w['verpasst']}, CPU {w['max_cpu'] / 11289.6:.0f} %, GPU {w['max_gpu'] / 11289.6:.0f} %", flush=True)
sys.exit(1 if S else 0)
