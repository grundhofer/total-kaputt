#!/usr/bin/env python3
"""Viele Ablaeufe aus einer Datei, je Zeile NAME FOLGE (siehe spieler.py), die in ZUGLEICH (2) Emulatoren zugleich laufen.   spielrunde.py DATEI [NAME ...]"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).resolve().parent; Z = [z.split(None, 1) for z in Path(sys.argv[1]).read_text().splitlines() if z.strip() and z[0] != "#"]; Z = [z for z in Z if not sys.argv[2:] or z[0] in sys.argv[2:]]
def lauf(z): return z[0], subprocess.run([sys.executable, str(H / "spieler.py"), z[0], z[1], "--spalten", "6"], capture_output=True, text=True)
S = 0
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 2))) as p:
    for n, q in p.map(lauf, Z): print(f"== {n}\n{q.stdout}{q.stderr[-400:]}", flush=True); S |= q.returncode
sys.exit(S)
