#!/usr/bin/env python3
"""Prueft den tiefsten Stapel eines Aufrufs im lokalen Speicher. stapel.py GRENZE DATEI.elf OBJDUMP FUNKTION...
Liest Rahmengroessen und Aufrufe aus dem Maschinencode; Rekursion oder Aufrufe ueber Zeiger sind ein Fehler."""
import re, subprocess, sys
grenze, elf, od, fn = int(sys.argv[1]), sys.argv[2], sys.argv[3], sys.argv[4:]
R, C, Z, f = {}, {}, set(), None
for z in subprocess.run([od, "-d", "--no-show-raw-insn", elf], capture_output=True, text=True, check=True).stdout.splitlines():
    m = re.match(r"^[0-9a-f]+ <(.+)>:$", z)
    if m: f = m[1]; R[f] = 0; C[f] = set(); continue
    if not f: continue
    m = re.search(r"\baddiu\s+sp,sp,-(\d+)", z)
    if m: R[f] = max(R[f], int(m[1]))
    m = re.search(r"\b(?:jal|j|b|bal)\s+[0-9a-f]+ <([^>+]+)>", z)
    if m and m[1] != f: C[f].add(m[1])
    if re.search(r"\bjalr\s", z): Z.add(f)
def tief(g, weg=()):
    if g in weg: sys.exit(f"stapel.py: Rekursion {' > '.join(weg)} > {g}")
    if g in Z: sys.exit(f"stapel.py: {g} ruft ueber einen Zeiger")
    return R[g] + max((tief(h, weg + (g,)) for h in C[g]), default=0)
s = 0
for g in fn:
    t = tief(g); print(f"Stapel {g}: {t} von {grenze} Byte"); s |= t > grenze
sys.exit(1 if s else 0)
