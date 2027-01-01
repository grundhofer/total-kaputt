#!/usr/bin/env python3
"""Bilderreihe eines Einsturzes zum Ansehen, nur mit Tasten gespielt.   film.py LEVEL WEG AUS.png [--ab BILDER] [--schritt N] [--zahl N] [--spalten N] [--elf ELF]
Zaehlt ab dem Zuenden (oder dem letzten Handgriff) in Bildern zu 1/30 s."""
import argparse, json, subprocess, sys
from pathlib import Path
from drehbuch import Level, VARIABLEN
VARIABLEN.update(n_strahl="u32", n_eisen="u32")
H = Path(__file__).resolve().parent; SP = H.parent
p = argparse.ArgumentParser(); p.add_argument("level", type=int); p.add_argument("weg"); p.add_argument("aus", type=Path); p.add_argument("--ab", type=int, default=0); p.add_argument("--schritt", type=int, default=3); p.add_argument("--zahl", type=int, default=30); p.add_argument("--spalten", type=int, default=6); p.add_argument("--elf", type=Path, default=SP / "build/bruchlast.elf"); a = p.parse_args()
l = Level(a.level); l.hin(); l.spiele(a.weg); l.warte(a.ab); t0 = l.vb
for _ in range(a.zahl): l.bild(); l.warte(a.schritt)
j = SP / "build/test" / f"film_{a.aus.stem}.json"; j.parent.mkdir(parents=True, exist_ok=True); l.fertig(j); o = j.with_suffix("")
r = subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(a.elf), str(j), "--aus", str(o), "--frist", "500"], capture_output=True, text=True)
e = json.loads((o / "ergebnis.json").read_text())["werte"]; w = [e[str(v)] for v in l.bilder]
print("Bild  gefallen koerper zeitlupe einsturz cpu% gpu% staub eisen strahlen"); [print(f"{(v - t0) // 2 + a.ab:4} {x['gefallen']:5} {x['n_koerper']:5} {x['zeitlupe']:5} {x['einsturz']:5} {x['mess_cpu'] / 11289.6:7.0f} {x['mess_gpu'] / 11289.6:5.0f} {x['n_staub_px']:7} {x['n_eisen']:4} {x['n_strahl']:4}") for v, x in zip(l.bilder, w)]
print("hoechstens CPU %.0f %% GPU %.0f %%, verpasst %d" % (w[-1]["max_cpu"] / 11289.6, w[-1]["max_gpu"] / 11289.6, w[-1]["verpasst"]))
b = sorted(o.glob("*.png")); subprocess.run([sys.executable, str(H / "blatt.py"), str(a.aus), str(a.spalten), *map(str, b)], check=True)
