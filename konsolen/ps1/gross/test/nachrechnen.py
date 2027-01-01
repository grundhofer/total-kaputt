#!/usr/bin/env python3
"""Rechnet der Kern im laufenden Spiel genau wie auf dem Mac? Spielt einen Ablauf mit der Fassung -DPROTOKOLL und rechnet jeden Kernaufruf nach.
  nachrechnen.py ablauf.json [PLAN] [--aus ORDNER]"""
import argparse, json, os, subprocess, sys
from pathlib import Path
H = Path(__file__).resolve().parent; SP = H.parent; W = SP.parents[2]
p = argparse.ArgumentParser(); p.add_argument("ablauf"); p.add_argument("plan", nargs="?", type=int, default=0); p.add_argument("--aus"); a = p.parse_args()
f = os.environ.get('FASSUNG_', f'prot{a.plan}'); B = SP / "build" / f; aus = Path(a.aus or B / "lauf")
os.environ.get("OHNE_BAU") or subprocess.run(["make", "-s", "-C", str(SP), f"FASSUNG={f}", f"ZUSATZ=-DPROTOKOLL -DPLAN={a.plan} -O2"], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
subprocess.run(["cc", "-O2", "-w", "-DST_PROFIL=2", "-DLV_OHNE_WEGE", "-DLV_ANZAHL=17", f"-I{B}/kern", f"-I{SP}", f"-I{W}/kern2/level", f"-I{W}/haeuser/erzeugt", str(H / "nachrechnen.c"), str(SP / "bauplan.c"), str(W / "kern2/kern/src/statik.c"), str(W / "kern2/level/level.c"), str(SP / "level/level_ps1.c"), str(W / "haeuser/erzeugt/haeuser.c"), "-o", str(B / "nachrechnen")], check=True)
d = json.loads(Path(a.ablauf).read_text()); d.update(bilder=[], lesen=[d["dauer"]], pruefen=[], funktionen=[], variablen=dict(protokoll="u32[8800]", protokoll_n="u32", protokoll_voll="u32", gefallen="u32", verpasst="u32")); (B / "ablauf.json").write_text(json.dumps(d))
subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(B / "bruchlast.elf"), str(B / "ablauf.json"), "--aus", str(aus), "--frist", "400"], stdout=subprocess.DEVNULL)
w = list(json.loads((aus / "ergebnis.json").read_text())["werte"].values())[-1]
r = subprocess.run([str(B / "nachrechnen")], input=f"{a.plan}\n" + "\n".join(map(str, w["protokoll"][:2 * w["protokoll_n"]])), capture_output=True, text=True)
print(f"Nachrechnen {Path(a.ablauf).stem}: {r.stdout.strip()}; gefallen {w['gefallen']} %, Eintraege {w['protokoll_n']}{' (Protokoll voll, Rest ungeprueft)' if w['protokoll_voll'] else ''}")
sys.exit(r.returncode or 0)
