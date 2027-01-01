#!/usr/bin/env python3
"""Ansehen: Levelbild und das Haus im Spiel aus mehreren Winkeln.   ansicht.py AUS.png LEVEL ... [--dreh a,b,c] [--elf ELF] [--weg A --nach BILDER]
Mit --weg wird vorher gespielt; dann ein Bild nach je BILDER/6. Druckt je Level die Bildzeiten."""
import argparse, json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; p = argparse.ArgumentParser(); p.add_argument("aus", type=Path); p.add_argument("level", type=int, nargs="+"); p.add_argument("--dreh", default="0,70,70"); p.add_argument("--elf", type=Path, default=SP / "build/bruchlast.elf"); p.add_argument("--weg"); p.add_argument("--nach", type=int, default=180); p.add_argument("--spalten", type=int); a = p.parse_args()
def lauf(nr):
    l = Level(nr); l.hin()
    if a.weg:
        l.spiele(a.weg)
        for _ in range(6): l.warte(a.nach // 6); l.bild()
    else:
        l.bilder = l.bilder[1:]
        for d in map(int, a.dreh.split(",")):
            if d: l.dreh(d)
            l.warte(12); l.bild()
    j = SP / "build/test" / f"ansicht_{nr}{a.weg or ''}.json"; j.parent.mkdir(parents=True, exist_ok=True); l.pruefen = []; l.fertig(j); o = j.with_suffix(""); subprocess.run(["rm", "-rf", str(o)]); r = subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(a.elf), str(j), "--aus", str(o), "--frist", "300"], capture_output=True, text=True)
    try: w = json.loads((o / "ergebnis.json").read_text())["werte"]
    except Exception: return nr, [], r.stdout[-600:] + r.stderr[-600:]
    w = [w[str(v)] for v in l.bilder]; return nr, sorted(o.glob("*.png")), f"Level {nr}: CPU " + " ".join(f"{x['mess_cpu'] / 11289.6:.0f}" for x in w) + " GPU " + " ".join(f"{x['mess_gpu'] / 11289.6:.0f}" for x in w) + f" % (hoechstens {w[-1]['max_cpu'] / 11289.6:.0f}/{w[-1]['max_gpu'] / 11289.6:.0f}), verpasst {w[-1]['verpasst']}, haengt {w[-1]['haengt']}, gefallen {w[-1]['gefallen']}, Punkte {w[-1]['punkt_nr']}"
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 4))) as p_: e = list(p_.map(lauf, a.level))
for _, _, t in e: print(t)
b = [str(x) for _, q, _ in e for x in q]
if b: a.aus.parent.mkdir(parents=True, exist_ok=True); subprocess.run([sys.executable, str(H / "blatt.py"), str(a.aus), str(a.spalten or max(len(q) for _, q, _ in e)), *b], check=True)
