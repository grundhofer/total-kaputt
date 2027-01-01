#!/usr/bin/env python3
"""Ruft kette/platte/exe.py. Liegt nur hier, weil ps1.mk Linkerskript und exe.py im selben Ordner sucht."""
import runpy, sys
from pathlib import Path
p = Path(__file__).resolve().parents[2] / "kette/platte/exe.py"; sys.argv[0] = str(p); runpy.run_path(str(p), run_name="__main__")
