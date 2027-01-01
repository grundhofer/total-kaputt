#!/usr/bin/env python3
"""pruefen.py eine_seite mit N Bildern Pause vor dem Zuenden: Ist links gegen rechts ein fester Unterschied oder Zufall?   seite_streu.py SPIELORDNER N N ..."""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
SP = Path(sys.argv[1]).resolve(); sys.path.insert(0, str(SP / "test")); from drehbuch import Buch
def lauf(n):
    b = Buch()
    for z in (2, 4, 7, 9): b.ladung((1, 1, z), 0)
    for x in (3, 6): b.ladung((x, 1, 1), 2)
    b.warte(n); b.zuenden(); M = []
    for _ in range(14): b.warte(60); M.append(b.vb); b.lesen.append(b.vb)
    a = SP / f"build/test/streu{n}.json"; a.parent.mkdir(parents=True, exist_ok=True); b.fertig(a); o = a.with_suffix(""); subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/plan0/bruchlast.elf"), str(a), "--aus", str(o), "--frist", "400"], capture_output=True)
    W = json.loads((o / "ergebnis.json").read_text())["werte"]; return f"{SP.name} Pause {n}: " + " ".join(f"{W[str(m)]['halb_weg'][0]}/{W[str(m)]['halb_weg'][1]}" for m in M)
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 2))) as p:
    for z in p.map(lauf, [int(x) for x in sys.argv[2:]]): print(z, flush=True)
