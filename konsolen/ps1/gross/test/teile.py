#!/usr/bin/env python3
"""Wohin geht die CPU-Zeit im Mittel? Zwei Messbauten (-DSTOPPEN) im selben Ablauf.   teile.py LEVEL ALT.elf NEU.elf   Prozent eines Bildes; S. = Schritt, sonst Malen"""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level, VARIABLEN
VARIABLEN.update({"s_teil": "u32[28]"}); H = Path(__file__).resolve().parent; SP = H.parent; N = "haus koerper haufen truemmer splitter staub dinge band wucht schatten sand boden himmel".split(); q = 11289.6
N = "haus koerper haufen truemmer splitter staub oben band wucht schatten sand boden S.bruecke S.effekte S.haufen S.flaechen S.hang S.klang S.zielen".split()
Z = ["n_truemmer", "n_staub", "n_koerper", "n_haufen", "n_flaechen", "n_sicht"]
def lauf(a):
    n, elf = a; l = Level(int(sys.argv[1])); l.hin(); L = []
    for _ in range(12): l.warte(5); L.append(l.vb)
    l.spiele("A"); M = []
    for _ in range(90): l.warte(7); M.append(l.vb)
    l.lesen += L + M; l.pruefen = []; l.bilder = [M[0]]; j = SP / f"build/test/teile{sys.argv[1]}{n}.json"; l.fertig(j); subprocess.run([sys.executable, str(SP / "test/lauf.py"), elf, str(j), "--aus", str(j.with_suffix("")), "--frist", "500"], capture_output=True); w = json.loads((j.with_suffix("") / "ergebnis.json").read_text())["werte"]
    return [[sum(w[str(v)][k] if i is None else w[str(v)][k][i] for v in X) / len(X) / (1 if k in Z else q) for k, i in [("mess_cpu", None), ("mess_mal", None), ("mess_spiel", None), ("mess_kern", None), ("mess_gpu", None)] + [(k, None) for k in Z] + [("s_teil", i) for i in range(19)]] for X in (L, M)]
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 2))) as p: E = list(p.map(lauf, [("alt", str(Path(sys.argv[2]).resolve())), ("neu", str(Path(sys.argv[3]).resolve()))]))
for t, k in (("Ruhe", 0), ("Einsturz", 1)): print(t, "alt>neu: " + ", ".join(f"{n} {a:.1f}>{b:.1f}" for n, a, b in zip(["CPU", "malen", "spiel", "kern", "GPU"] + Z + N, E[0][k], E[1][k]) if a > .15 or b > .15))
