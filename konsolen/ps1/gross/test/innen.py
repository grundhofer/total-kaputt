#!/usr/bin/env python3
"""Begehen nur mit Tasten.   innen.py HAUS(15..17) "h100 r27 X l27 R100 O b" [--name N]
   h/R = vor/zurueck gehen, r/l = rechts/links drehen, e/w = seitwaerts links/rechts, o/u = Blick hoch/runter (je Bilder), X Kreuz, O zuenden, D Zuendstufe, Q Werkzeug, pN warten, b Bild"""
import argparse, json, os, re, subprocess, sys
from pathlib import Path
from drehbuch import VARIABLEN
H = Path(__file__).resolve().parent; SP = H.parent; p = argparse.ArgumentParser(); p.add_argument("haus", type=int); p.add_argument("weg"); p.add_argument("--name", default="innen"); p.add_argument("--elf", default=str(SP / os.environ.get("ELF", "build/bruchlast.elf"))); p.add_argument("--soll", default="haengt == 0"); a = p.parse_args()
vb = 260; E = []; B = []
def taste(t, n, pause=2):
    global vb
    for k in t.split("+"): E.append([vb, k, n * 2])
    vb += (n + pause) * 2
taste("START", 3, 140)
for _ in range(3): taste("RUNTER", 2, 6)
taste("KREUZ", 3, 26)
for _ in range(a.haus - 15): taste("RECHTS", 2, 24)
B.append(vb); taste("KREUZ", 3, 30)
for z, n in re.findall(r"([a-zA-Z])(\d*)", a.weg):
    n = int(n or 1)
    if z in "hRrlew": taste({"h": "HOCH", "R": "RUNTER", "r": "RECHTS", "l": "LINKS", "e": "L1", "w": "L2"}[z], n, 6)
    elif z in "ou": taste("R2+" + {"o": "HOCH", "u": "RUNTER"}[z], n, 4)
    elif z == "X": taste("KREUZ", 2, 8)
    elif z == "O": taste("KREIS", 18, 0)
    elif z == "D": taste("DREIECK", 2, 4)
    elif z == "Q": taste("QUADRAT", 2, 4)
    elif z == "p": vb += 2 * n
    elif z == "b": B.append(vb); vb += 4
j = SP / "build/test" / f"{a.name}{a.haus}.json"; V = VARIABLEN | {"fig_x": "s32", "fig_z": "s32", "fig_w": "s32", "fig_y": "s32", "lad_n": "u32", "in_lunte": "u32", "in_erg": "u32", "in_sterne": "u32[3]", "s_teil": "u32[28]", "zahl_": "u32[6]"}
if "stopp" not in a.elf: V.pop("s_teil"); V.pop("zahl_")
json.dump(dict(dauer=vb + 4, eingaben=E, bilder=B, lesen=B + [vb], variablen=V, funktionen=[], pruefen=[{"wert": a.soll, "bei": vb}]), open(j, "w")); o = j.with_suffix(""); subprocess.run(["rm", "-rf", str(o)])
q = subprocess.run([sys.executable, str(SP / "test/lauf.py"), a.elf, str(j), "--aus", str(o), "--frist", "400"], capture_output=True, text=True)
try: w = json.loads((o / "ergebnis.json").read_text())["werte"]
except Exception: sys.exit(q.stdout[-600:] + q.stderr[-600:])
for v in B + [vb]: e = w[str(v)]; 'zahl_' in e and print('    Flaechen/teilen/sichtbar/Ecken/Stuecke', e['zahl_'][:5]); 's_teil' in e and print('   ', ' '.join(f'{n}:{t / 11289.6:.0f}' for n, t in zip('haus koerper haufen truemmer splitter staub anzeige band wucht schatten sand boden S.bruecke S.effekte S.haufen S.flaechen S.hang S.klang S.zielen'.split(), e['s_teil']) if t > 5000)); print(v, f"Zustand {e['zustand']} x {e['fig_x'] / 1024 + 8:.2f} z {e['fig_z'] / 1024 + 6:.2f} y {e['fig_y'] / 64:.1f} w {e['fig_w']} Ziel {e['ziel_zelle'] % 24 if e['ziel_zelle'] < 65535 else '-'}/{e['ziel_zelle'] // 288}/{e['ziel_zelle'] // 24 % 12} Ladungen {e['lad_n']} gefallen {e['gefallen']} CPU {e['mess_cpu'] / 11289.6:.0f} GPU {e['mess_gpu'] / 11289.6:.0f} Worte {e['max_frei']} verpasst {e['verpasst']} haengt {e['haengt']} Erg {e['in_erg']} Lunte {e['in_lunte']}")
print("gut" if q.returncode == 0 else "FEHLER " + q.stdout[-300:])
