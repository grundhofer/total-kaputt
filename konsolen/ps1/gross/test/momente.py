#!/usr/bin/env python3
"""Jeder moegliche Zuendmoment eines Weges: Ein ruhendes Haus wiederholt sich alle 24 Bilder (gemessen in Level 6, Pausen 0 bis 79), also sind 24 Pausen vor dem Zuenden alle Faelle.   [SEK=10] momente.py WEG LEVEL [MOMENT ...]
Gilt fuer Wege, bei denen vor dem Zuenden nichts bricht (nur Ladungen). Endet SEK Sekunden nach dem Zuenden (manche Haeuser knarren laenger als 10), zeigt das Gefallene und Ort x/y/z eines getroffenen Nachbarblocks. Rueckgabe 0 = Nachbar immer heil, Ziel immer erreicht und hoechstens 40 % Schutt draussen (sonst reisst das Band)."""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import drehbuch
H = Path(__file__).resolve().parent; SP = H.parent; ABL = SP / "build/test"; WEG, NR = sys.argv[1], int(sys.argv[2]); M = [int(a) for a in sys.argv[3:]] or list(range(24)); drehbuch.VARIABLEN["nb_ort"] = "s32"
def lauf(m):
    l = drehbuch.Level(NR); l.hin(); w = l.wege[WEG]; i = [s[0] for s in w].index("LV_ZUENDEN"); l.wege[1], l.wege[2] = w[:i], w[i:]; l.spiele(1); l.warte(m); l.spiele(2); l.bilder = []; los = l.vb
    for _ in range(2 * int(os.environ.get("SEK", 10))): l.warte(15); l.lesen.append(l.vb)
    a = ABL / f"moment{NR}{WEG}_{m}.json"; l.fertig(a); o = a.with_suffix(""); subprocess.run([sys.executable, str(H / "lauf.py"), str(SP / os.environ.get("ELF", "build/bruchlast.elf")), str(a), "--aus", str(o), "--frist", "500"], capture_output=True)
    W = {int(v): x for v, x in json.loads((o / "ergebnis.json").read_text())["werte"].items()}; x = W[max(W)]; t = next((v - los for v in sorted(W) if W[v]["nachbar_weg"]), 0); c = x["nb_ort"]; gut = not x["nachbar_weg"] and x["gefallen"] >= l.prozent and 100 * x["schutt_aussen"] <= 40 * x["schutt_menge"]
    return f"Level {NR} {WEG} Moment {m:2}: {'gut   ' if gut else 'FEHLER'} gefallen {x['gefallen']} % (Ziel {l.prozent}), Schutt draussen {100 * x['schutt_aussen'] // max(1, x['schutt_menge'])} %" + (f", Nachbar -{x['nachbar_weg']} bei {c % 24}/{c // 288}/{c // 24 % 12}, {t / 59.8:.0f} s nach dem Zuenden" if x["nachbar_weg"] else ""), gut
if __name__ == "__main__":
    ABL.mkdir(parents=True, exist_ok=True); schlecht = 0
    with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 4))) as p:
        for z, gut in p.map(lauf, M): print(z, flush=True); schlecht += not gut
    print(f"{len(M) - schlecht} von {len(M)} Momenten gut"); sys.exit(schlecht > 0)
