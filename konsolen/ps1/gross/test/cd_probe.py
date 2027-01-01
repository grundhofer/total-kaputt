#!/usr/bin/env python3
"""Dasselbe Spiel von der Scheibe: baut build/bruchlast.cue/.bin und spielt einen Weg, einmal als EXE und einmal vom Abbild.   cd_probe.py [LEVEL] [WEG]
Verglichen werden die Bilder. Der Start von der Scheibe dauert laenger, deshalb zaehlen beide Laeufe ab dem Eintritt ins Programm."""
import json, runpy, subprocess, sys
from pathlib import Path
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; K = SP.parent / "kette"; nr = int(sys.argv[1]) if len(sys.argv) > 1 else 4; weg = sys.argv[2] if len(sys.argv) > 2 else "A"
exe = SP / "build/bruchlast.exe"; cue = SP / "build/bruchlast.cue"; subprocess.run([sys.executable, str(SP / "platte/cd.py"), str(K.parents[2] / "ketten/ps1/mkpsxiso/bin/mkpsxiso"), str(exe), str(cue)], check=True)
l = Level(nr); l.hin(); l.spiele(weg)
for _ in range(4): l.warte(40); l.bild()
j = SP / "build/test/cd.json"; j.parent.mkdir(parents=True, exist_ok=True); l.fertig(j); echt = subprocess.run; aus = {}
for art in ("exe", "cd"):
    def lauf(b, *a, **k):
        if isinstance(b, list) and any(str(x).startswith("-loadexe=") for x in b) and art == "cd": b = [x for x in b if not str(x).startswith("-loadexe=")]; b.insert(1, f"-iso={cue}")
        return echt(b, *a, **k)
    o = SP / "build/test" / f"cd_{art}"; subprocess.run = lauf; sys.argv = ["lauf.py", str(SP / "build/bruchlast.elf"), str(j), "--aus", str(o), "--frist", "300"]
    try: runpy.run_path(str(H / "lauf.py"), run_name="__main__"); r = 0
    except SystemExit as e: r = e.code
    subprocess.run = echt; aus[art] = (r, {b.name: b.read_bytes() for b in o.glob("bild_*.png")})
a, b = aus["exe"][1], aus["cd"][1]; gleich = sum(a[n] == b.get(n) for n in a); print(f"EXE: Rueckgabe {aus['exe'][0]}, {len(a)} Bilder. Scheibe: Rueckgabe {aus['cd'][0]}, {len(b)} Bilder, davon {gleich} gleich"); sys.exit(0 if aus["cd"][0] == aus["exe"][0] == 0 and len(b) == len(a) else 1)
