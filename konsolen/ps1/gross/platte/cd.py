#!/usr/bin/env python3
"""Ruft kette/platte/cd.py mit dem endgueltigen Namen. Aufruf: cd.py mkpsxiso programm.exe aus.cue
Die gemeinsame Datei schreibt den Arbeitstitel als Namen der Scheibe; hier wird er in cd.xml ersetzt, bevor mkpsxiso laeuft. Auf der Scheibe sind nur A-Z, 0-9 und _ erlaubt."""
import re, runpy, subprocess, sys
from pathlib import Path
p = Path(__file__).resolve().parents[2] / "kette/platte/cd.py"; echt = subprocess.run; alt = Path(sys.argv[2]).stem.upper()[:8] + ".EXE"
def run(b, *a, **k):
    x = Path(b[-1]); t, n = re.subn(r'(volume|volume_set)="BRUCHLAST"', r'\1="TOTAL_KAPUTT"', x.read_text()); assert n == 2, "kette/platte/cd.py hat sich geaendert"
    x.write_text(t.replace(f'name="{alt}"', 'name="TOTALKAP.EXE"')); c = x.with_name("SYSTEM.CNF"); c.write_bytes(c.read_bytes().replace(alt.encode(), b"TOTALKAP.EXE")); return echt(b, *a, **k)
subprocess.run = run; sys.argv[0] = str(p); runpy.run_path(str(p), run_name="__main__")
