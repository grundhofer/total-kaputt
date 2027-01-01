#!/usr/bin/env python3
"""Schadensmodus nur mit Tasten: Ladungen legen, zuenden, Rechnung abwarten. Das Geld muss auf den Euro dem Mac-Lauf gleichen (mac/mac.sh plan).
   schaden.py KARTE PLAN ...   PLAN = x/y/z/stufe,x/y/z/stufe   Schalter: --bilder 40,90 (Bilder nach der Zuendung, 30 je s)  --nochmal (gleich noch einmal, Ladungen liegen schon)  --dreh (waehrend des Laufs die Kamera drehen)  --streu N (Pausen)"""
import argparse, json, os, random, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from drehbuch import Level
H = Path(__file__).resolve().parent; SP = H.parent; p = argparse.ArgumentParser(); p.add_argument("karte", type=int); p.add_argument("plan", nargs="+"); p.add_argument("--bilder", default=""); p.add_argument("--nochmal", action="store_true"); p.add_argument("--dreh", action="store_true"); p.add_argument("--streu", type=int, default=0); p.add_argument("--protokoll", action="store_true"); p.add_argument("--nurplan", action="store_true"); p.add_argument("--soll", default=""); p.add_argument("--elf", default=str(SP / "build/bruchlast.elf")); p.add_argument("--nur", type=int, default=0, help="nur so viele Takte spielen"); p.add_argument("--nursoll", action="store_true"); p.add_argument("--spur", action="store_true"); a = p.parse_args()
def soll(t):                                   # Geld in 100 Euro und Takte vom Mac. build/mac/soll.json merkt sie sich
    f = SP / "build/mac/soll.json"; m = json.loads(f.read_text()) if f.exists() else {}; k = f"{a.karte} {t}"
    if os.environ.get("OHNE_BAU"): return m[k]
    z = subprocess.run([str(SP / "build/mac/mac"), "plan", str(a.karte), *t.split(",")], capture_output=True, text=True).stdout.splitlines()[-1]; m[k] = [int(z.split(": ")[1].split(" ")[0]) // 100, int(z.split("Takt ")[1].split(",")[0])]; f.write_text(json.dumps(m)); return m[k]
def lauf(t):
    plan = [tuple(map(int, q.split("/"))) for q in t.split(",")]; l = Level(13 + a.karte); r = random.Random(a.streu); l.schaden_hin(); geld, takte = SOLL[t]
    if a.streu: l.warte(r.randrange(90))
    l.schaden_lege(plan); l.bild()
    if not a.nurplan:
        for mal in range(2 if a.nochmal else 1):
            l.zuenden(); ab = l.vb - 4
            if a.dreh: l.e += [[ab + 40, "L2", 90], [ab + 300, "L1", 200]]
            for b in [int(x) for x in a.bilder.split(",") if x]: l.vb = ab + 2 * b; l.bild()
            l.vb = ab + 2 * (a.nur or takte + takte // 2 + 180); l.bild(); l.pruefe(f"geld_zuletzt == {geld} and haengt == 0")
            if mal == 0 and a.nochmal: l.taste("KREUZ", 3, 40); l.bild()
    n = f"schaden{a.karte}_{t.replace('/', '-').replace(',', '_')}{'d' if a.dreh else ''}{a.streu or ''}"; j = SP / "build/test" / f"{n}.json"; j.parent.mkdir(parents=True, exist_ok=True); l.fertig(j); d = json.loads(j.read_text()); d["variablen"] |= {"geld_zuletzt": "u32", "lad_n": "u32"} | ({"spur": "u32[400]", "spur2": "u32[400]"} if a.spur else {}) | ({"protokoll": "u32[8800]", "protokoll_n": "u32"} if a.protokoll else {}) | ({"s_teil_max": "u32[28]"} if "stopp" in a.elf else {}); j.write_text(json.dumps(d)); o = j.with_suffix(""); subprocess.run(["rm", "-rf", str(o)])
    q = subprocess.run([sys.executable, str(SP / "test/lauf.py"), a.elf, str(j), "--aus", str(o), "--frist", "400"], capture_output=True, text=True)
    try: w = json.loads((o / "ergebnis.json").read_text())["werte"]
    except Exception: return False, t + ": " + q.stdout[-500:] + q.stderr[-500:]
    for v, c in l.ziele:                      # Liegt die Ladung wirklich dort? Sonst waere der Vergleich wertlos
        z = w.get(str(v), {}).get('ziel_zelle')
        if z is not None and z != c: return False, f"{t}: FALSCH GEZIELT {z % 24}/{z // 288}/{z // 24 % 12} statt {c % 24}/{c // 288}/{c // 24 % 12}"
    e = w[str(max(map(int, w)))]
    if "s_teil_max" in e: print(t, "teuerstes Bild:", ' '.join(f'{n}:{v / 11289.6:.0f}' for n, v in zip("haus koerper haufen truemmer splitter staub anzeige band wucht schatten sand boden S.bruecke S.effekte S.haufen S.flaechen S.hang S.klang S.zielen".split(), e["s_teil_max"]) if v > 5000), "Kern", e["max_cpu_bild"])
    ist = e["geld_zuletzt"]; gut = a.nurplan or ist == geld; return gut and not e["haengt"], f"{t}: {'gut' if gut else 'FALSCH'} ROM {ist * 100:,} Mac {geld * 100:,}  CPU max {e['max_cpu'] / 11289.6:.0f} %  GPU max {e['max_gpu'] / 11289.6:.0f} %  verpasst {e['verpasst']}  haengt {e['haengt']}"
if a.soll: SOLL = json.loads(a.soll)
else: SOLL = {t: soll(t) for t in a.plan}
if a.nursoll: sys.exit(print(SOLL))
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 2))) as x: e = list(x.map(lauf, a.plan))
for g, t in e: print(t)
sys.exit(not all(g for g, _ in e))
