#!/usr/bin/env python3
# Holt die vier Stahl-Level (dort 14 bis 17) aus kern2/level/level_n64.c nach level/stahl_level.h (hier 13 bis 16). Aufruf: werkzeuge/stahl_level.py
import re
from pathlib import Path
H = Path(__file__).resolve().parent; s = (H / '../../../../kern2/level/level_n64.c').read_text()
aus = ['/* Erzeugt von werkzeuge/stahl_level.py aus kern2/level/level_n64.c (Baulisten: erweiterung/stahl/level/STAHL.md). Nicht von Hand aendern. */']
def um(t, n): return re.sub(r'\b(haus|nachbar|sand|stab|rette|weg|w)%d([A-Z]?)\b' % n, lambda m: f'{m[1]}_s{n - 13}{m[2]}', t)
zeilen = []
for n in range(14, 18):
    t = re.search(r'/\* ---- Level %d:.*?\n#endif\n#endif\n' % n, s, re.S)[0].rsplit('#endif\n', 1)[0]
    aus.append(um(t.replace(f'Level {n}:', f'Level {n - 1}:'), n))
    r = re.search(r'\n  (\{[^\n]*haus%d,.*\}),\n' % n, s)[1]
    r = re.sub(r'WEGE\(\d+, (\d+)\)', r'WEGE_S(\1)', r); r = re.sub(r'WEG\(\d+\)', f'WEG_S(weg_s{n - 13})', r)
    zeilen.append(f'  [{n - 2}] = {um(r, n)},')
# Sandbett von Level 15: je zwei Bloecke breiter als in kern2. Dort lagen 43 bis 47 % des Schutts daneben (erlaubt 40), der dritte Stern war Glueckssache; jetzt hoechstens 34 % [G]
alt = 'sand_s3[] = {{-7, 5, 6, 17}}'; assert sum(alt in a for a in aus) == 1; aus = [a.replace(alt, 'sand_s3[] = {{-7, 5, 4, 19}}') for a in aus]
aus.append('#ifndef LV_OHNE_WEGE\n#define WEGE_S(n) n\n#define WEG_S(w) w\n#else\n#define WEGE_S(n) 0\n#define WEG_S(w) 0\n#endif\n#define STAHL_LEVEL \\\n' + ' \\\n'.join(zeilen) + '\n')
(H / '../level/stahl_level.h').write_text('\n'.join(aus))
