#!/usr/bin/env python3
"""Unbemalte Punkte (magenta) im Bau -DLUECKEN zaehlen.   luecken.py LEVEL ...   Rundum in Ruhe und waehrend Weg A"""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level
sys.path.insert(0, str(Path(__file__).resolve().parent)); H = Path(__file__).resolve().parent; SP = H.parent; q = sys.argv[1:]; sys.argv = sys.argv[:1]
import struct, zlib
def zahl(p):
    d = p.read_bytes(); i = 8; z = b""
    while i < len(d):
        n = struct.unpack(">I", d[i:i + 4])[0]; t = d[i + 4:i + 8]
        if t == b"IHDR": w, h = struct.unpack(">II", d[i + 8:i + 16])
        if t == b"IDAT": z += d[i + 8:i + 8 + n]
        i += 12 + n
    r = zlib.decompress(z); return sum(r[y * (w * 3 + 1) + 1 + 3 * x] > 240 and r[y * (w * 3 + 1) + 2 + 3 * x] < 8 and r[y * (w * 3 + 1) + 3 + 3 * x] > 240 for y in range(h) for x in range(w))
def lauf(nr):
    l = Level(nr); l.hin(); l.bilder = []; [(l.dreh(d), l.warte(4), l.bild()) for d in (60, 90, 90, 90)]; l.dreh(-330); l.spiele("A"); [(l.warte(30), l.bild()) for _ in range(20)]; l.pruefen = []
    j = SP / f"build/test/luecke{nr}.json"; j.parent.mkdir(parents=True, exist_ok=True); l.fertig(j); o = j.with_suffix(""); subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/luecken/bruchlast.elf"), str(j), "--aus", str(o), "--frist", "500"], capture_output=True)
    n = {p.name: zahl(p) for p in sorted(o.glob("bild_*.png"))}; return f"Level {nr}: {sum(n.values())} unbemalte Punkte in {len(n)} Bildern " + str({k: v for k, v in n.items() if v})
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 4))) as p: [print(z, flush=True) for z in p.map(lauf, map(int, q))]
