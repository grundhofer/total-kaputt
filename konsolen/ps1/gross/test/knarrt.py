#!/usr/bin/env python3
"""Begehen, waehrend das Haus arbeitet: Kosten der letzten 600 Bilder eines Laufs von innen.py.   knarrt.py build/test/NAMEnn   (Prozent eines Bildes)"""
import json, sys
for o in sys.argv[1:]:
    W = json.loads(open(o + "/ergebnis.json").read())["werte"]; w = W[str(max(map(int, W)))]; v = w["verlauf"]; r = [v[i:i + 8] for i in range(0, 4800, 8)]; r = sorted((q for q in r if q[0]), key=lambda q: q[6]); p = 256 / 11289.6; n = len(r)
    print(o.split("/")[-1], f"Zustand {w['zustand']} gefallen {w['gefallen']} verpasst {w['verpasst']}; CPU Mittel {sum(q[0] for q in r) * p / n:.0f}, ueber 100 %: {sum(q[0] * p > 100 for q in r)} von {n}")
    for q in sorted(r, key=lambda q: -q[0])[:6]: print("   Bild", q[6], " ".join(f"{t} {q[i] * p:.0f}" for t, i in (("CPU", 0), ("GPU", 1), ("Kern", 2), ("Koerper", 3), ("Malen", 4), ("Spiel", 5))), "wach", q[7] & 255, "sparen", q[7] >> 8)
    for a in range(0, n, 60): b = r[a:a + 60]; print("   ab", b[0][6], "Mittel", " ".join(f"{t} {sum(q[i] for q in b) * p / len(b):.0f}" for t, i in (("CPU", 0), ("Kern", 2), ("Malen", 4), ("Spiel", 5))), "max", round(max(q[0] for q in b) * p), "ueber", sum(q[0] * p > 100 for q in b))
