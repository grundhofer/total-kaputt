#!/usr/bin/env python3
"""Alte Spielstaende: Karten der Fassungen 1 (acht Level), 2 (zwoelf Level), 3 und eine beschaedigte ins neue Spiel stecken und nachsehen, was ankommt.   spielstand.py KARTE.mcd (eine vom Spiel beschriebene, z. B. aus build/test/schaden1_*/karte1.mcd)"""
import json, runpy, shutil, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
SP = Path(__file__).resolve().parent.parent; NAME = b"BESLES-00000BRUCHLA"
if sys.argv[1] == "--mit":                     # innerer Aufruf: lauf.py, aber mit eingelegter Karte
    karte = sys.argv[2]; sys.argv = sys.argv[3:]; echt = subprocess.run
    def run(b, *a, **k):
        if "-run" in b: shutil.copy(karte, next(x for x in b if x.startswith("-memcard1="))[10:])
        return echt(b, *a, **k)
    subprocess.run = run; runpy.run_path(sys.argv[0], run_name="__main__"); sys.exit()
roh = bytearray(Path(sys.argv[1]).read_bytes()); n = next(n for n in range(1, 16) if roh[n * 128 + 10:n * 128 + 29] == NAME); ort = (n * 64 + 2) * 128
def summe(b):
    u = 0x42525543
    for x in b: u = (u * 33 + x) & 0xffffffff
    return struct.pack("<I", u) + b
b12 = [100 + 7 * i for i in range(12)]; s12 = [i % 8 for i in range(12)]; w = [1, 1, 0, 1, 1, 1, 0, 0]
v3 = bytes(roh[ort:ort + 68]); assert summe(v3[4:]) == v3 and v3[48] == 3, "die Karte traegt keinen Stand der Fassung 3"
F = {"fassung1": (summe(struct.pack("<8H8B8BB3x", *b12[:8], *s12[:8], *w, 1)), b12[:8] + [0] * 4, [0, 0]), "fassung2": (summe(struct.pack("<12H12B8BB3x", *b12, *s12, *w, 2)), b12, [0, 0]),
     "fassung3": (v3, list(struct.unpack_from("<12H", v3, 4)), list(struct.unpack_from("<2H", v3, 50))), "kaputt": (b"\x55" + v3[1:], [0] * 12, [0, 0])}
def lauf(f):
    d, best, geld = F[f]; o = SP / "build/test"; k = bytearray(roh); k[ort:ort + 128] = d + bytes(128 - len(d)); s = k[ort:ort + 127]; (o / f"karte_{f}.mcd").write_bytes(k); j = o / f"stand_{f}.json"
    json.dump(dict(dauer=420, eingaben=[], bilder=[], lesen=[420], variablen={"bestwert": "u32[12]", "geld_best": "u32[2]", "karte_zustand": "u32", "haengt": "u32"}, funktionen=[], pruefen=[]), open(j, "w"))
    q = subprocess.run([sys.executable, __file__, "--mit", str(o / f"karte_{f}.mcd"), str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(j), "--aus", str(j.with_suffix("")), "--frist", "200"], capture_output=True, text=True)
    try: e = json.loads((j.with_suffix("") / "ergebnis.json").read_text())["werte"]["420"]
    except Exception: return False, f"{f}: {q.stdout[-300:]}{q.stderr[-300:]}"
    gut = e["bestwert"] == best and e["geld_best"] == geld and not e["haengt"]; return gut, f"{f}: {'gut' if gut else 'FALSCH'}  best {e['bestwert']} (soll {best})  Geld {e['geld_best']} (soll {geld})"
with ThreadPoolExecutor(2) as x: R = list(x.map(lauf, F))
for g, t in R: print(t)
sys.exit(not all(g for g, _ in R))
