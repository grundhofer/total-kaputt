#!/bin/bash
# Viele zufaellige Plaene auf vier Kernen, dazu alle einzelnen Ladungen.   mac/reihe.sh KARTE [ANZAHL]   Ergebnis: build/mac/reihe_KARTE.txt, Auswertung auf den Schirm
cd "$(dirname "$0")/.."; k=$1; n=${2:-4000}; mac/mac.sh plan $k 5/1/3 > /dev/null; a=build/mac/r$k
for s in 1 2 3 4; do build/mac/mac suche $k $((n/4)) $s > ${a}_$s.txt & done; for t in 0 1; do build/mac/mac einzeln $k $t 2 > ${a}_e$t.txt & done; wait; cat ${a}_e0.txt ${a}_e1.txt > ${a}_e.txt
cat ${a}_[1-4].txt > build/mac/reihe_$k.txt; python3 - build/mac/reihe_$k.txt ${a}_e.txt <<'P'
import sys, collections
z = [l.split() for l in open(sys.argv[1])]; e = [l.split() for l in open(sys.argv[2])]; g = lambda l: int(l[0])
print(len(z), "zufaellige Plaene. Marken:", dict(sorted(collections.Counter(l[1] for l in z).items())), " Kette:", dict(sorted(collections.Counter(int(l[2]) for l in z).items())), " laengster Lauf", max(int(l[3]) for l in z))
for m in (1, 2, 3):
    b = [l for l in z if len(l) == 5 + m]; print(f"{m} Ladung(en): {len(b)} Plaene, Marken", dict(sorted(collections.Counter(l[1] for l in b).items())), "beste:", "; ".join(f"{g(l)*100:,} [{' '.join(l[5:])}]" for l in sorted(b, key=g, reverse=True)[:4]))
print(f"Jede Zelle einzeln mit jeder Stufe: {len(e)}, Marken", dict(sorted(collections.Counter(l[1] for l in e).items())), "beste:", "; ".join(f"{g(l)*100:,} [{l[2]}]" for l in sorted(e, key=g, reverse=True)[:5]))
P
