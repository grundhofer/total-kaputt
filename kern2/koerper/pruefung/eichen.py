#!/usr/bin/env python3
"""eichen.py <ordner> : vergleicht gezaehlte Takte (takte.sh, MIPS I) mit Zaehlern je Tick und bestimmt die Kosten je Einheit.
Vorher: GCC=1 pruefung/takte.sh <ordner>/m n 6"""
import subprocess, sys, os
T = sys.argv[1]; H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
s = open(H + '/koerper.c').read(); marke = "  for (i = 0; i < KOE_KOERPER; i++) if (S.k[i].zustand == KOE_ZERFAELLT) { zerfall("
assert s.count(marke) == 1
s = '#include <stdio.h>\n' + s.replace(marke, '  printf("C %u %d %d %d %d %d %d %d %d %d\\n", S.tick, wach, Z.punkte, Z.n, Z.np, Z.tests & 255, Z.tests >> 8, (int)S.z.brocken, (int)frei, S.j.phase);\n' + marke)
open(T + '/kal.c', 'w').write(s); open(T + '/kalm.c', 'w').write('#include <stdlib.h>\n#include "szenen.h"\nint main(int c,char**v){pr_start(atoi(v[1]));while(pr_schritt());}')
D = '-DST_PROFIL=2 -DKOE_NX=24 -DKOE_NY=12 -DKOE_NZ=12'.split() + os.environ.get('KOE_EXTRA', '').split()
subprocess.check_call(['/opt/homebrew/opt/llvm/bin/clang', '-w', '-O1', *D, '-I' + H, '-I' + H + '/../kern/include', '-I' + H + '/pruefung', T + '/kal.c', T + '/kalm.c', H + '/pruefung/szenen.c', '-o', T + '/kal'])
X, Y, W = [], [], []
for sc in [1, 2, 3, 5, 0, 9] + list(range(1000, 1030)):
    c = subprocess.run([T + '/kal', str(sc)], capture_output=True, text=True).stdout.splitlines()
    t = subprocess.run([T + '/m/r3000', T + '/m/koe.elf', str(sc), 't'], capture_output=True, text=True).stdout.splitlines()
    cc = {int(l.split()[1]): [int(x) for x in l.split()[2:]] for l in c if l[0:2] == 'C '}
    for l in t:
        if l[0:2] != 'T ': continue
        k, y = int(l.split()[1]), int(l.split()[2]); r = cc[k]
        if r[0] == 0 and r[8] == 0: continue
        X.append([1] + r[:7]); Y.append(y); W.append((sc, k, r))
ruhig = [i for i in range(len(Y)) if W[i][2][8] == 0]; n = len(X[0])         # Kosten nur aus Ticks ohne Teilarbeit
A = [[sum(X[i][a] * X[i][b] for i in ruhig) for b in range(n)] + [sum(X[i][a] * Y[i] for i in ruhig)] for a in range(n)]
for i in range(n):
    p = max(range(i, n), key=lambda r: abs(A[r][i])); A[i], A[p] = A[p], A[i]
    for r in range(n):
        if r != i: f = A[r][i] / A[i][i]; A[r] = [a - f * b for a, b in zip(A[r], A[i])]
b = [A[i][n] / A[i][i] for i in range(n)]
print(dict(zip('fest koerper punkt kontakt paar pruefung treffer brocken'.split(), [round(v) for v in b])))
e = sorted(Y[i] - sum(p * q for p, q in zip(X[i], b)) for i in ruhig); print('Abweichung ohne Teilen: 5 %', round(e[len(e) // 20]), '95 %', round(e[len(e) * 19 // 20]), 'groesste', round(e[-1]))
for i in sorted(range(len(Y)), key=lambda i: -Y[i])[:200:12]: print(W[i][:2], Y[i], W[i][2])
q = sorted(Y); print('Ticks', len(Y), 'ueber 170000:', sum(y > 170000 for y in Y), 'ueber 200000:', sum(y > 200000 for y in Y), '99 %', q[len(q) * 99 // 100], 'groesster', q[-1])
