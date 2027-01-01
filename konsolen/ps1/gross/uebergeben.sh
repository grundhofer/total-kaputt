#!/bin/sh
# Legt den letzten Bau als fertiges Spiel nach fertig/ps1-gross: Programm, CD-Abbild, Adressen fuer den Selbsttest, Pruefsumme in spielen.sh. Danach laeuft der Selbsttest
set -eu
S=$(cd "$(dirname "$0")" && pwd); W=$S/../../..; Z=$W/fertig/ps1-gross; K=$W/ketten/ps1; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
mkdir -p "$Z/emulator" "$Z/bilder"; cp "$S/fertig/spielen.sh" "$Z/"; cp "$S/fertig/selbsttest.lua" "$Z/emulator/"     # Memory Cards und Einstellungen in emulator/ bleiben
make -s -j6 -C "$S" >/dev/null 2>&1; cp "$S/build/bruchlast.exe" "$Z/total-kaputt.exe"; cp "$S/build/bruchlast.exe" "$T/total-kaputt.exe"
python3 "$S/platte/cd.py" "$K/mkpsxiso/bin/mkpsxiso" "$T/total-kaputt.exe" "$T/total-kaputt.cue"; cp "$T/total-kaputt.bin" "$T/total-kaputt.cue" "$Z/"; cat "$Z/total-kaputt.cue"
python3 - "$S/build/bruchlast.elf" "$K/gcc/bin/mipsel-none-elf-nm" "$Z/emulator/adressen.lua" <<'P'
import struct, subprocess, sys
elf, nm, aus = sys.argv[1:]; s = {t[2]: t[0] for t in (z.split() for z in subprocess.run([nm, elf], capture_output=True, text=True, check=True).stdout.splitlines()) if len(t) == 3}
open(aus, "w").write("-- Erzeugt von konsolen/ps1/gross/uebergeben.sh, gilt nur fuer genau dieses Programm\nEINTRITT = 0x%x\nADR = {%s}\n" % (struct.unpack_from("<I", open(elf, "rb").read(), 24)[0], ", ".join(f"{n} = 0x{s[n]}" for n in "zustand sprache level_wahl kosten n_eingriffe verpasst haengt bild_nr".split())))
P
h=$(shasum "$Z/total-kaputt.exe" | cut -d' ' -f1); sed -i '' "s/^SOLL=[0-9a-f]*/SOLL=$h/" "$Z/spielen.sh"; echo "total-kaputt.exe $h"; "$Z/spielen.sh" --pruefen | tail -2
