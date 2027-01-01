#!/usr/bin/env python3
"""Spielt eine feste Tastenfolge vom Titel an und macht Bilder in Reihe: so sieht man, was ein Mensch sieht.
  spieler.py NAME "START:3 w140 RUNTER:2 KREUZ:3 w24 [30*10] L1+KREUZ:5 ..." [--soll AUSDRUCK] [--elf DATEI]
  TASTE:n = n Bilder druecken, dann 2 Bilder Pause; wN = N Bilder warten; b = Bild; [N*k] = k Bilder im Abstand von N Bildern. Ergebnis: build/test/NAME, Bogen build/test/NAME.png"""
import argparse, json, os, re, subprocess, sys
from pathlib import Path
from drehbuch import VARIABLEN
SP = Path(__file__).resolve().parents[1]; p = argparse.ArgumentParser(); p.add_argument("name"); p.add_argument("folge"); p.add_argument("--soll", default="haengt == 0"); p.add_argument("--elf", default=str(SP / "build/bruchlast.elf")); p.add_argument("--stapel", action="store_true", help="wie tief der Stapel reichte und was zwischen Programm und Stapel nie beschrieben wurde"); p.add_argument("--start", type=int, default=170 if os.environ.get("BL_FRAGE") else 260); p.add_argument("--spalten", type=int, default=5); a = p.parse_args()
vb = a.start; E = []; B = []
for s in re.findall(r"\[\d+\*\d+\]|\S+", a.folge):
    if m := re.fullmatch(r"\[(\d+)\*(\d+)\]", s):
        for _ in range(int(m[2])): B.append(vb); vb += 2 * int(m[1])
    elif m := re.fullmatch(r"w(\d+)", s): vb += 2 * int(m[1])
    elif s == "b": B.append(vb); vb += 2
    else:
        t, n = s.split(":") if ":" in s else (s, "2"); [E.append([vb, k, 2 * int(n)]) for k in t.split("+")]; vb += 2 * int(n) + 4
j = SP / "build/test" / f"{a.name}.json"; j.parent.mkdir(parents=True, exist_ok=True); o = j.with_suffix(""); subprocess.run(["rm", "-rf", str(o)])
V = {k: v for k, v in VARIABLEN.items() if k != "verlauf" or os.environ.get("VERLAUF")} | {"in_erg": "u32", "in_lunte": "u32", "modus": "u32", "geld_zuletzt": "u32", "fig_x": "s32", "fig_z": "s32"}
ENDE = int(next(z.split()[0] for z in subprocess.run([str(SP / "../../../ketten/ps1/gcc/bin/mipsel-none-elf-nm"), a.elf], capture_output=True, text=True).stdout.splitlines() if z.endswith(" _spaet_ende")), 16) if a.stapel else 0
if a.stapel: V["_spaet_ende"] = f"u32[{(0x801fff00 - ENDE) // 4}]"
json.dump(dict(dauer=vb + 4, eingaben=E, bilder=B, lesen=B + [vb], variablen=V, funktionen=[], pruefen=[{"wert": a.soll, "bei": vb}]), open(j, "w"))
q = subprocess.run([sys.executable, str(SP / "test/lauf.py"), a.elf, str(j), "--aus", str(o), "--frist", "900"], capture_output=True, text=True)
try: W = json.loads((o / "ergebnis.json").read_text())["werte"]
except Exception: sys.exit(q.stdout[-600:] + q.stderr[-600:])
alt = None
for v in sorted(map(int, W)):
    e = W[str(v)]; z = (e["zustand"], e["level_wahl"], e["gefallen"], e["n_eingriffe"], e["lad_n"], e["verpasst"], e["haengt"])
    if z != alt: print(f"{v:6} Bild {B.index(v) + 1 if v in B else '-':>3} Zustand {z[0]:2} Level {z[1]:2} gefallen {z[2]:3} % Eingriffe {z[3]} Ladungen {z[4]} Nachbar -{e['nachbar_weg']} verpasst {z[5]} haengt {z[6]} CPU {e['max_cpu'] / 11289.6:.0f} GPU {e['max_gpu'] / 11289.6:.0f}"); alt = z
if a.stapel: r = W[str(max(map(int, W)))]["_spaet_ende"]; n = next(i for i, x in enumerate(r) if x); print(f"Stapel bis {0x801fff00 - ENDE - 4 * n} Byte tief, unberuehrt {4 * n} Byte ab {ENDE:x}")
print("gut" if not q.returncode else "FEHLER " + "; ".join(x for x in q.stdout.splitlines() if "FEHL" in x)[-300:])
if B: subprocess.run([sys.executable, str(SP / "test/blatt.py"), str(j.with_suffix(".png")), str(a.spalten)] + [str(x) for x in sorted(o.glob("bild_*.png"))])
sys.exit(q.returncode)
