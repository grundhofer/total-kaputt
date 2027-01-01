#!/usr/bin/env python3
"""Nur Mac: spielt alle Wege aus level/ mit den Regeln DIESES Spiels (Kern 24 breit, eigene Koerperfassung, eigene Fussregel) und zufaelligen Eingabezeiten.
  loesungen.py [Laeufe] [--original]     --original: urspruengliche Fussregel. Kein PS1-Lauf; den macht test/siege.py
  loesungen.py 40 --weg LEVEL '=2,1,9,4,3,1;3,0,0,0,0,0;' ...     beliebige Wege probieren"""
import json, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).resolve().parent; SP = H.parent; W = SP.parents[2]; LV = W / "kern2/level"; N = next((int(a) for a in sys.argv[1:] if a.isdigit()), 40)
def main():
    with tempfile.TemporaryDirectory() as t:
        t = Path(t); subprocess.run([sys.executable, str(SP / "breit.py"), str(t)], check=True)
        q = (SP / "level/level_ps1.c").read_text(); q, n = re.subn(r"(WEG\(4\)), 3, 0,", r"\1, 0, 0,", q); (t / "level_ps1.c").write_text(q); (t / "spieler.c").write_text((LV / "spieler.c").read_text().replace("lv_uebergabe(P.l, gemeldet)", "ue_uebergabe(P.l, gemeldet)").replace('#include "stoffe.h"', '#include "stoffe.h"\nvoid ue_uebergabe(const LvLevel *l, void (*melden)(const StStueck *s));'))
        subprocess.run(["clang", "-std=gnu99", "-O2", "-w", "-DST_PROFIL=2", "-DKOE_NX=24", "-DKOE_NY=12", "-DKOE_NZ=12", "-DKOE_SCHLAG_AB=2", *(["-DUE_WIE_ORIGINAL"] if "--original" in sys.argv else []), *os.environ.get("DEF", "").split(), f"-I{t}", f"-I{SP}", f"-I{SP}/fremd", f"-I{LV}", "-include", str(SP / "fremd/haerte.h"),
            str(t / "spieler.c"), str(LV / "level.c"), str(W / "kern2/schaden/schaden.c"), str(t / "level_ps1.c"), str(H / "ue_mac.c"), str(SP / "fremd/koerper.c"), str(W / "kern2/kern/src/statik.c"), "-lm", "-o", str(t / "sp")], check=True)
        wege = [(l, w) for l in range(1, 13) for w in re.findall(r"\{'(\w)'", re.search(rf"weg{l}\[\] = (.*?);\n", q)[1])]
        if "--weg" in sys.argv: i = sys.argv.index("--weg"); wege = [(int(sys.argv[i + 1]), w) for w in sys.argv[i + 2:]]     # frei: art,x,y,z,richtung,wert; mit = davor (2 Ladung, 3 Zuenden, 0 Hammer)
        def lauf(lw):
            l, w = lw; e = f"{l} {w} 6700 0 1 k 0 0 5400\n" + "".join(f"{l} {w} {b} 30 {s} k 0 26000 5400\n" for s in range(2, N + 1) for b in ((6700, 3350, 2233)[s % 3],))
            r = [json.loads(z) for z in subprocess.run([str(t / "sp")], input=e, capture_output=True, text=True, check=True).stdout.splitlines()]; ziel = 70, 70, 75, 90, 70, 70, 60, 80, 70, 75, 65, 75
            ok = sum(x["gef"] >= ziel[l - 1] and x["nb"] == 0 and x["ruht"] for x in r); g = sorted(x["gef"] for x in r)
            return f"Level {l} {w}: {ok:3}/{len(r)} mit Ziel und heilem Nachbarn; gefallen {g[0]}-{g[len(g)//2]}-{g[-1]} %, Nachbar getroffen {sum(x['nb'] > 0 for x in r)}-mal, hoechstens {max(x['nb'] for x in r)}, ruht nicht {sum(not x['ruht'] for x in r)}, heil geblieben {min(x['blieb'] for x in r)}, Kosten {r[0]['kosten']}", w in "ABC" and ok < len(r)
        with ThreadPoolExecutor(8) as p: R = list(p.map(lauf, wege))
        for z, _ in R: print(z)
        return any(f for _, f in R)
sys.exit(main())
