#!/usr/bin/env python3
"""Rechenzeit gegen das alte Spiel: derselbe Weg mit denselben Tasten in beiden Fassungen, Prozent eines Bildes (1/30 s).   vergleich.py ALT.elf LEVEL ... [-sN]   (-sN: N Laeufe mit zufaelligen Pausen, gemittelt)
Mittel und Spitze ab dem ersten Handgriff bis 26 s nach dem letzten."""
import json, os, random, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; T = SP / "build/test"; T.mkdir(parents=True, exist_ok=True); ALT = Path(sys.argv[1]).resolve(); q = 11289.6
def lauf(a):
    nr, n, elf, s = a; l = Level(nr); l.hin(); v0 = l.vb; l.lesen.append(v0); l.spiele("A", zufall=random.Random(s) if s else None)
    for _ in range(26): l.warte(30); l.lesen.append(l.vb)
    l.pruefen = []; l.bilder = [v0]; j = T / f"zeit{nr}{n}{s}.json"; l.fertig(j); subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(elf), str(j), "--aus", str(j.with_suffix("")), "--frist", "500"], capture_output=True); w = json.loads((j.with_suffix("") / "ergebnis.json").read_text())["werte"]
    a, e = w[str(v0)], w[str(l.vb)]; b = e["bild_nr"] - a["bild_nr"]; return [(e["summe_cpu"] - a["summe_cpu"]) * 256 / b / q, (e["summe_gpu"] - a["summe_gpu"]) * 256 / b / q, e["max_cpu"] / q, e["max_gpu"] / q, e["verpasst"], e["gefallen"]]
if __name__ == "__main__":
    nr = [int(x) for x in sys.argv[2:] if x[0] != "-"]; S = next((int(x[2:]) for x in sys.argv[2:] if x[:2] == "-s"), 0); auf = [(n, k, f, s) for n in nr for s in (range(1, S + 1) if S else (0,)) for k, f in (("alt", ALT), ("neu", SP / "build/bruchlast.elf"))]
    with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 4))) as p:
        sm = {}
        for (n, k, _, s), e in zip(auf, p.map(lauf, auf)): sm.setdefault((n, k), []).append(e); print(f"Level {n} {k}{f' Saat {s}' if s else ''}: Mittel CPU {e[0]:.1f} GPU {e[1]:.1f}, Spitze CPU {e[2]:.0f} GPU {e[3]:.0f}, verpasst {e[4]}, gefallen {e[5]} %", flush=True)
        for (n, k), e in sm.items() if S else (): print(f"Level {n} {k}, {S} Laeufe: Mittel CPU {sum(x[0] for x in e) / S:.1f} GPU {sum(x[1] for x in e) / S:.1f}, Spitze CPU {max(x[2] for x in e):.0f} GPU {max(x[3] for x in e):.0f}, verpasst {sum(x[4] for x in e)}")
