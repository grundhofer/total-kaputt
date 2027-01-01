#!/usr/bin/env python3
"""Spielt zufaellig (feste Saat) und achtet auf Haenger, verlorene Bloecke und Uneinigkeit zwischen Kern, Physik und Anzeige.
  affe.py [erste Saat] [Anzahl] [PLAN]      Rueckgabe 0 = alles gut
Jede Saat laeuft zweimal: Fassung -DPRUEFEN (Weltpruefung, kostet Zeit) und die normale (Bildzeiten). Gerade Saaten nehmen fast nur Ladungen."""
import json, os, random, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).resolve().parent; SP = H.parent; s0, n, plan = (int(x) for x in (sys.argv[1:] + ["1", "4", "0"][len(sys.argv) - 1:])[:3])
f = f"pruef{plan}"; B = SP / "build" / f; subprocess.run(["make", "-s", "-C", str(SP), f"FASSUNG={f}", f"ZUSATZ=-DPRUEFEN -DPLAN={plan} -O2"], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
N = f"plan{plan}"; subprocess.run(["make", "-s", "-C", str(SP), f"FASSUNG={N}", f"ZUSATZ=-DPLAN={plan}"], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
V = {k: "u32" for k in "bild_nr gefallen nachbar_weg verpasst haengt welt_fehler welt_fehler_art welt_bloecke welt_soll welt_geprueft n_stuecke stueck_max n_eingriffe max_cpu max_gpu n_frei max_frei".split()}
def lauf(s):
    r = random.Random(s); t = 60; e = []; hart = s % 2 == 0
    if hart: e = [[60, "QUADRAT", 4], [72, "QUADRAT", 4]]; t = 84
    while t < 3400:
        w = r.random()
        if w < .12 and not hart: e.append([t, "QUADRAT", 4]); t += 8
        elif w < .55: a, b = r.choice(("LINKS", "RECHTS")), r.choice(("HOCH", "RUNTER")); i, j = r.randrange(4, 70), r.randrange(4, 40); e += [[t, a, i], [t, b, j]]; t += max(i, j) + 4
        elif w < .85: e.append([t, "KREUZ", r.choice((4, 28))]); t += 44
        elif w < .93: e.append([t, "KREIS", 24]); t += 30 + r.randrange(100)
        elif w < .97: i = r.randrange(20, 160); e.append([t, r.choice(("L1", "L2")), i]); t += i + 4
        else: e.append([t, "DREIECK", 4]); t += 8
    a = B / f"affe{s}.json"; a.write_text(json.dumps(dict(dauer=3500, eingaben=e, bilder=[3490], variablen=V, lesen=[1000, 2000, 3490], funktionen=[], pruefen=[{"wert": "haengt == 0 and welt_fehler == 0 and welt_geprueft > 20", "bei": 3490}])))
    q = subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(B / "bruchlast.elf"), str(a), "--aus", str(B / f"affe{s}"), "--frist", "500"], capture_output=True, text=True); w = list(json.loads((B / f"affe{s}/ergebnis.json").read_text())["werte"].values())[-1]
    d = json.loads(a.read_text()); d["variablen"] = {k: v for k, v in V.items() if k[:4] != "welt"}; d["pruefen"] = [{"wert": "haengt == 0 and verpasst == 0", "bei": 3490}]; a2 = B / f"affe{s}n.json"; a2.write_text(json.dumps(d))
    q2 = subprocess.run([sys.executable, str(SP / "test/lauf.py"), str(SP / "build" / N / "bruchlast.elf"), str(a2), "--aus", str(B / f"affe{s}n"), "--frist", "500"], capture_output=True, text=True); n = list(json.loads((B / f"affe{s}n/ergebnis.json").read_text())["werte"].values())[-1]
    return s, q.returncode | q2.returncode, dict(gefallen=w["gefallen"], nachbar_weg=w["nachbar_weg"], n_stuecke=w["n_stuecke"], stueck_max=w["stueck_max"], welt_fehler=w["welt_fehler"], welt_fehler_art=w["welt_fehler_art"], haengt=w["haengt"] + n["haengt"], normal_gefallen=n["gefallen"], normal_verpasst=n["verpasst"], normal_cpu=n["max_cpu"], normal_gpu=n["max_gpu"])
with ThreadPoolExecutor(int(os.environ.get("ZUGLEICH", 4))) as p: R = list(p.map(lauf, range(s0, s0 + n)))
for s, c, w in R: print(f"Saat {s}: {'gut' if not c else 'FEHLER'}", " ".join(f"{k}={v}" for k, v in w.items()))
sys.exit(any(c for _, c, _ in R))
