#!/usr/bin/env python3
"""Schrift am Haus im Schadensmodus -> quelle/schaden_stoffe_daten.h. Aufruf: python3 werkzeuge/schaden_stoffe.py. Alle anderen Texturen: stoffe_kleid.py"""
from pathlib import Path
def schild(wort, G):
    """Leuchtschrift 128x16, I4: Schrift 2 bis 15 hell, Grund 1. Buchstaben aus schrift.py"""
    b = sum(9 for _ in wort) - 1; m = [[1] * 128 for _ in range(16)]; x0 = 64 - b * 13 // 18
    for i, c in enumerate(wort):
        for y in range(8):
            for x in range(8):
                if G[c][y][x]:
                    for u in range(int(x0 + i * 13 + x * 1.5), int(x0 + i * 13 + (x + 1) * 1.5)):
                        for v in (y * 3 // 2 + 2, (y * 3 + 2) // 2 + 2):
                            if 0 <= u < 128 and v < 16: m[v][u] = 15
    return "{" + ",".join(str(z[x] << 4 | z[x + 1]) for z in m for x in range(0, 128, 2)) + "}"
def main():
    S = {}; exec((Path(__file__).parent / "schrift.py").read_text().split("def main")[0].split("\nZEICHEN")[0].split('if __name__')[0], S)
    aus = ["/* Erzeugt von werkzeuge/schaden_stoffe.py. Nicht von Hand aendern */", "#pragma once", "#include <stdint.h>"]
    aus.append("static const uint8_t so_schild[2][1024] __attribute__((aligned(16))) = {" + schild("KAUFHAUS", S["G"]) + ",\n" + schild("SPEICHER", S["G"]) + "};")
    (Path(__file__).parent / "../quelle/schaden_stoffe_daten.h").write_text("\n".join(aus) + "\n")
if __name__ == "__main__": main()
