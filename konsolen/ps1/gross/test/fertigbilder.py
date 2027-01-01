#!/usr/bin/env python3
"""Die acht Bilder fuer fertig/ps1-gross/bilder, nur mit Tasten gespielt.   fertigbilder.py ZIELORDNER [LEVEL ...]
Zeitangaben: Bilder zu 1/30 s nach dem Zuenden oder dem letzten Handgriff. Nach Aenderungen am Bau neu ansehen."""
import shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; ZIEL = Path(sys.argv[1])
AUF = {(1, "A"): {220: "3-level1-kippt"}, (5, "A"): {268: "4-level5-faellt"}, (6, "A"): {8: "5-level6-sprengung"}, (7, "A"): {420: "6-level7-zerbricht"}, (8, "A"): {410: "7-level8-hotel", 950: "8-ergebnis-drei-sterne"}}
def lauf(x):
    (nr, weg), b = x; l = Level(nr); n = {}
    if nr == 1: n[250] = "1-titel"; l.vb = 260
    l.hin()
    if nr == 1: l.e.append([l.vb, "R1", 60]); n[l.vb + 40] = "2-lastansicht-level1"; l.vb += 70
    l.spiele(weg); n |= {l.vb + 2 * t: name for t, name in b.items()}; l.vb = max(n) + 4; l.bilder = sorted(n); a = SP / "build/test" / f"fb{nr}.json"; l.fertig(a); o = a.with_suffix("")
    subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(a), "--aus", str(o), "--frist", "900"], capture_output=True)
    for v, name in n.items(): shutil.copy(o / f"bild_{v:05d}.png", ZIEL / f"{name}.png")
    return " ".join(sorted(n.values()))
if __name__ == "__main__":
    ZIEL.mkdir(parents=True, exist_ok=True); (SP / "build/test").mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(2) as p: [print(z, flush=True) for z in p.map(lauf, [x for x in AUF.items() if not sys.argv[2:] or str(x[0][0]) in sys.argv[2:]])]
