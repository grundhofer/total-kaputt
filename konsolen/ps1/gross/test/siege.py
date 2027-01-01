#!/usr/bin/env python3
"""Der Nachweis: jedes Level vom Titel aus nur mit Tasten gewinnen.   siege.py [WEG] [LEVEL ...] [--streu N]    WEG = A (Vorgabe) oder B
--streu N: jedes Level N-mal mit zufaelligen Pausen zwischen den Handgriffen; zeigt, wie verlaesslich der Weg im ROM ist.
Die Tasten baut drehbuch.py aus den Loesungen in level/level_ps1.c. Eigener Weg: '=2,x,y,z,seite,stufe;3,0,0,0,0,0;' (0 Hammer, 1 Kanone, 2 Ladung, 3 Zuenden)
Rueckgabe 0 = alle gewonnen (ohne --streu mit drei Sternen), kein Bild verpasst."""
import json, os, random, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; ABL = SP / "build/test"; EIGEN = next((a[1:] for a in sys.argv[1:] if a[0] == "="), ""); WEG = "C" if EIGEN else next((a for a in sys.argv[1:] if a.isalpha()), "A"); STREU = int(sys.argv[sys.argv.index("--streu") + 1]) if "--streu" in sys.argv else 0; NR = [int(a) for a in sys.argv[1:sys.argv.index("--streu") if STREU else None] if a.isdigit()] or list(range(1, 13)); GRUND = ("geschafft", "steht noch", "Nachbar zerstoert")
def lauf(auftrag):
    nr, saat = auftrag; l = Level(nr); l.hin()
    if EIGEN: l.wege["C"] = [(("LV_HAMMER", "LV_KANONE", "LV_LADUNG", "LV_ZUENDEN")[k[0]], *k[1:]) for k in ([int(x) for x in s.split(",")] for s in EIGEN.split(";") if s)]
    l.spiele(WEG, zufall=random.Random(saat) if saat else None)
    for i in range(40 if nr == 7 else 26): l.warte(24 if i < 12 else 60); l.bild()
    l.pruefe(f"zustand == 8 and erg_gewonnen == 1 and gefallen >= {l.prozent} and erg_sterne " + ("& 1" if saat else "== 7")); l.pruefe("haengt == 0 and verpasst == 0 and max_cpu < 1128960 and max_gpu < 1128960"); name = f"sieg{nr}{WEG}" + (f"_{saat}" if saat else ""); a = ABL / f"{name}.json"; l.fertig(a)
    r = subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / os.environ.get("ELF", "build/bruchlast.elf")), str(a), "--aus", str(ABL / name), "--frist", "500"], capture_output=True, text=True); e = json.loads((ABL / name / "ergebnis.json").read_text()); W = e["werte"]; w = list(W.values())[-1]
    treff = sum(W[str(v)]["ziel_zelle"] == z for v, z in l.ziele if str(v) in W); erst = next((int(v) for v, x in W.items() if x["zustand"] == 8), 0); st = "".join("*" if w["erg_sterne"] >> i & 1 else "-" for i in range(3))
    z = f"Level {nr} {WEG}{f' Saat {saat}' if saat else ''}: {'gut   ' if not r.returncode else 'FEHLER'} {GRUND[w['erg_grund']] if w['zustand'] == 8 else 'Zustand ' + str(w['zustand'])}, gefallen {w['gefallen']} % (Ziel {l.prozent}), Kosten {w['kosten']}/{l.sparsam}, Sterne {st}, Nachbar -{w['nachbar_weg']}, Punkte {w['erg_punkte']}, Schutt draussen {100 * w['schutt_aussen'] // max(1, w['schutt_menge'])} %; Fadenkreuz {treff}/{len(l.ziele)}, Ergebnis nach {erst / 59.8:.0f} s; CPU {w['max_cpu'] / 11289.6:.0f} %, GPU {w['max_gpu'] / 11289.6:.0f} %, verpasst {w['verpasst']}"
    if r.returncode: z += "\n   " + "\n   ".join(e["fehler"] or [x for x in r.stdout.splitlines() if "FEHLER" in x][-3:])
    return z, r.returncode
if __name__ == "__main__":
    ABL.mkdir(parents=True, exist_ok=True); os.environ.get("OHNE_BAU") or subprocess.run(["make", "-s", "-C", str(SP)], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL); s = 0
    with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 4))) as p:
        for z, c in p.map(lauf, [(n, s) for n in NR for s in (range(1, STREU + 1) if STREU else (0,))]): print(z, flush=True); s |= c
    sys.exit(1 if s else 0)
