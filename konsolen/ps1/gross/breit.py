#!/usr/bin/env python3
"""Legt den gemeinsamen Statikkern mit einem Raster von 24x12x12 statt 16x12x12 bereit, damit der Nachbar echte Statik hat.
Der Quelltext von kern/src/statik.c bleibt Zeichen fuer Zeichen gleich; geaendert wird nur eine Zahl in der Kopfdatei.
  breit.py ZIELORDNER"""
import re, sys
from pathlib import Path
W = Path(__file__).resolve().parents[3]; Z = Path(sys.argv[1]); Z.mkdir(parents=True, exist_ok=True)
t = (W / "kern2/kern/include/statik.h").read_text(); a, b = t.split("#elif ST_PROFIL == ST_PROFIL_PS1", 1)
b, n = re.subn(r"#define ST_NX 16\n", "#define ST_NX 24   /* Vertrag: 16. Rechts daneben steht der Nachbar */\n", b, count=1)
if n != 1: sys.exit("breit.py: ST_NX 16 im PS1-Profil nicht gefunden, Vertrag geaendert?")
(Z / "statik.h").write_text(a + "#elif ST_PROFIL == ST_PROFIL_PS1" + b)
(Z / "stoffe.h").write_text((W / "kern2/kern/include/stoffe.h").read_text())
