#!/usr/bin/env python3
"""Der gemeinsame Start aller Tests: kette/test/lauf.py, dazu der Schalter pruef_ohne_frage.   Aufruf wie dort.
Die Laeufe beginnen ohne Spielstand, da fragt das Spiel zuerst nach der Sprache. Der Schalter wird im Speicher des unveraenderten Programms gesetzt,
sobald es anlaeuft; der Titel kommt dann sofort wie frueher, und alle Tastenfolgen passen. Umgebung BL_FRAGE=1: Frage stellen, wie beim Spieler (test/sprache.py). BL_SPRACHE=1: dieselben Tests auf Englisch, zum Ansehen."""
import os, runpy, subprocess, sys
from pathlib import Path
L = Path(__file__).resolve().parents[2] / "kette/test/lauf.py"; echt = subprocess.run
def run(b, *a, **k):
    if isinstance(b, list) and "-run" in b and not os.environ.get("BL_FRAGE"):
        nm = echt([str(L.parents[4] / "ketten/ps1/gcc/bin/mipsel-none-elf-nm"), sys.argv[1]], capture_output=True, text=True, check=True).stdout; ort = {z.split()[-1]: int(z.split()[0], 16) for z in nm.splitlines() if len(z.split()) == 3}; adr = ort.get("pruef_ohne_frage")
        if adr:      # aeltere Fassungen zum Vergleich kennen die Frage nicht
            o = Path(next(x for x in b if x.startswith("-portable="))[10:]); (o / "frage.lua").write_text("local r = PCSX.getMemPtr(); BP_FRAGE = PCSX.addBreakpoint(KONFIG.eintritt, 'Exec', 4, 'frage', function() r[0x%x] = 1; return true end)\n" % (adr & 0x1fffff) + ("BP_SPRACHE = PCSX.addBreakpoint(0x%x, 'Exec', 4, 'sprache', function() r[0x%x] = 1; r[0x%x] = 1; return true end)\n" % (ort["ablauf_start"], ort["sprache"] & 0x1fffff, ort["wahl_an"] & 0x1fffff) if os.environ.get("BL_SPRACHE") else "")); b = b[:-1] + [f"-dofile={o / 'frage.lua'}", b[-1]]
    return echt(b, *a, **k)
subprocess.run = run; sys.argv[0] = str(L); runpy.run_path(str(L), run_name="__main__")
