#!/usr/bin/env python3
"""ruhe.h (einschwingen.c) -> ruhe.bin fuers VRAM-Lager und ruhe_tab.h.   ruhe_packen.py ruhe.h ruhe.bin ruhe_tab.h
Jeder Zustand beginnt auf einer neuen Zeile zu 768 Byte."""
import re, struct, sys
from pathlib import Path
t = Path(sys.argv[1]).read_text(); roh = bytearray(); tab = []
for m in re.finditer(r"RUHE(\d+)_TICKS = (\d+), RUHE\d+_BYTES = (\d+) };\nstatic const u8 ruhe\d+\[(\d+)\] = \{([\d,]*)\}", t):
    d = bytes(int(v) for v in m[5].split(',') if v); assert len(d) == int(m[4]); tab.append((int(m[1]), int(m[2]), int(m[3]), len(roh), len(d))); roh += d; roh += b'\0' * (-len(roh) % 768)
Path(sys.argv[2]).write_bytes(roh)
Path(sys.argv[3]).write_text('/* Erzeugt von ruhe_packen.py */\n#ifndef RUHE_TAB_H\n#define RUHE_TAB_H\ntypedef struct { u8 plan; u16 ticks, laenge; u32 bytes, ab; } RuheTab;\nstatic const RuheTab RUHE_T[] __attribute__((unused)) = {' + ', '.join(f'{{{p}, {k}, {n}, {b}, {a}}}' for p, k, b, a, n in tab) + '};\n#endif\n')
print(f'{len(tab)} Zustaende, laengster {max(x[4] for x in tab)} Byte')
