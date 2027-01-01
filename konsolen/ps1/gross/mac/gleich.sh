#!/bin/bash
# Laeuft ein Plan im Spiel genauso ab wie auf dem Mac? Vergleicht alle Aufrufe der Statik und nennt den ersten Unterschied.
#   mac/gleich.sh KARTE x/y/z/stufe ...
set -u; cd "$(dirname "$0")/.."; K=$1; shift; P=$(IFS=,; echo "$*")
sed 's/mac_spur/mac_prot/g; s/-DSPUR=${SPUR:-1}/-DPROTOKOLL/' mac/spur.sh > mac/prot_.sh; (bash mac/prot_.sh plan $K "$@" 2> build/mac/prot.txt | tail -1 | cut -c1-120) &
nice make -j4 FASSUNG=protx ZUSATZ="-DPROTOKOLL -O2" > build/make_p.txt 2>&1 || { grep error build/make_p.txt; exit 1; }
wait; rm mac/prot_.sh; python3 test/schaden.py $K $P --elf build/protx/bruchlast.elf --protokoll
python3 - build/test/schaden${K}_$(echo $P | tr '/,' '-_')/ergebnis.json <<'P'
import json, sys
w = list(json.load(open(sys.argv[1]))['werte'].values())[-1]; R = [(w['protokoll'][2*i], w['protokoll'][2*i+1]) for i in range(w['protokoll_n'])]
M = [tuple(map(int, l.split())) for l in open('build/mac/prot.txt') if len(l.split()) == 2 and l.split()[0].isdigit()]; f = lambda e: (e[0] >> 28, e[0] >> 16 & 4095, e[0] & 65535, e[1])
def ab(L):                                     # ab der ersten Sprengung, jeder Takt einzeln
    i = next(i for i, e in enumerate(L) if e[0] >> 28 == 8); a = []
    for x in map(f, L[i:]):
        if x[0] == 10: a += [(1, 0, x[2], 1)] * x[3]
        elif x[0] != 11: a.append(x)
    return a
R, M = ab(R), ab(M)
for i, (a, b) in enumerate(zip(R, M)):
    if a != b:
        t = sum(x[0] == 1 for x in R[:i]); print('Unterschied nach', t, 'Takten der Statik, Aufruf', i); [print('  Spiel', R[k], ' Mac', M[k]) for k in range(max(0, i - 3), i + 9)]; break
else: print('gleich', len(R), len(M))
P
