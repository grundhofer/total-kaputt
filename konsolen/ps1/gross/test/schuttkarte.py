#!/usr/bin/env python3
"""Wo liegt der Schutt am Ende?   schuttkarte.py LEVEL [WEG] [SAAT ...]   Zeichnet je Lauf die Karte von oben (x nach rechts, z nach unten; 0-9 drinnen, a-j draussen = Hoehe in halben Bloecken; . und Leerzeichen = leer)
und trennt, wieviel drinnen und draussen liegt. Ohne SAAT der Lauf ohne Zufall (0)."""
import json, os, random, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import drehbuch
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; ABL = SP / "build/test"; HX, HZ, R = 48, 36, 12
nr = int(sys.argv[1]); weg = next((a for a in sys.argv[2:] if a.isalpha()), "A"); saat = [int(a) for a in sys.argv[2:] if a.isdigit()] or [0]
def lauf(s):
    l = Level(nr); l.hin(); l.spiele(weg, zufall=random.Random(s) if s else None)
    for i in range(26): l.warte(24 if i < 12 else 60); l.bild()
    name = f"karte{nr}{weg}_{s}"; a = ABL / (name + ".json"); l.fertig(a); d = json.loads(a.read_text()); d["variablen"].update(ha_h=f"u8[{HX * HZ}]", drin="u32[72]", schutt_ox="s32", schutt_oz="s32"); d["lesen"] = d["lesen"][-26:] + d["lesen"][:1]; a.write_text(json.dumps(d))
    subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(a), "--aus", str(ABL / name), "--frist", "500"], capture_output=True)
    W = {int(k): v for k, v in json.loads((ABL / name / "ergebnis.json").read_text())["werte"].items()}; t = [f"== Level {nr} {weg} Saat {s}"]; v = W[max(W)]
    for k in sorted(W): x = W[k]; t.append(f"  {k:5} Zustand {x['zustand']} gefallen {x['gefallen']:3} draussen {x['schutt_aussen']:5}/{x['schutt_menge']:5} Mitte {x['schutt_ox'] / 16:.1f}/{x['schutt_oz'] / 16:.1f} Band {x['band_ab']}")
    for z in range(HZ): t.append(f"{z - R:4} " + "".join((lambda h, dr: ("." if h < 4 else str(min(9, h // 8))) if dr else (" " if h < 4 else "abcdefghij"[min(9, h // 8)]))(v["ha_h"][x * HZ + z], v["drin"][z * 2 + (x >> 5)] >> (x & 31) & 1) for x in range(HX)))
    return "\n".join(t)
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 4))) as p:
    for t in p.map(lauf, saat): print(t, flush=True)
