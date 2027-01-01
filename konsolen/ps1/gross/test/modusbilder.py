#!/usr/bin/env python3
"""Einzelbilder aller Spielarten, nur mit Tasten gespielt.   modusbilder.py ZIELORDNER ABLAUF.json:VBLANK:NAME ...   (Ablaeufe wie bei trailer.py)"""
import json, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
SP = Path(__file__).resolve().parent.parent; Z = Path(sys.argv[1]); Z.mkdir(parents=True, exist_ok=True); S = {}
for a in sys.argv[2:]: n, v, name = a.split(":"); S.setdefault(n, {})[int(v) // 2 * 2] = name
def lauf(x):
    n, b = x; d = json.loads(Path(n).read_text()); ende = max(b) + 4; d |= dict(variablen={"haengt": "u32"}, funktionen=[], pruefen=[], dauer=ende, bilder=sorted(b), lesen=[ende], eingaben=[e for e in d["eingaben"] if e[0] < ende - 8])
    j = SP / "build/test" / f"mb_{Path(n).stem}.json"; j.write_text(json.dumps(d)); o = j.with_suffix(""); shutil.rmtree(o, ignore_errors=True); subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(j), "--aus", str(o), "--frist", "900"], stdout=subprocess.DEVNULL)
    for v, name in b.items(): shutil.copy(o / f"bild_{v:05d}.png", Z / f"{name}.png")
with ThreadPoolExecutor(2) as p: list(p.map(lauf, S.items()))
