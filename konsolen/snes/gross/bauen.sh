#!/bin/sh
# Baut das Spiel-ROM: build/spiel/bruchlast.sfc. Fuer Pruefungen setzt pruefen.sh mit BL_DIREKT=1..12 das Haus, mit dem es ohne Titel losgeht
set -eu
s=$(cd "$(dirname "$0")" && pwd); w=$s/../../..; C=${BL_CALYPSI:-$w/ketten/snes/calypsi}; z=$s/build/spiel; mkdir -p "$z"
[ -x "$C/bin/cc65816" ] || { echo "Calypsi fehlt in $C - siehe ../kette/LIESMICH.md" >&2; exit 1; }
python3 "$s/werkzeug/bilder.py" "$z"; cd "$z"
m="--code-model=large --data-model=small"; i="-DST_PROFIL=1 -DBL_ASM=1 -I $w/kern/include -I $s/kern -I $s/spiel -I $s/../kette/start -I $w/spiel/ton -I $w/spiel/ton/snes -I $z"
echo 'const volatile __far unsigned short LEVEL_START = 0, pruef_ohne_frage = 0;' > level.c      # beide setzt nur pruefen.sh in seiner Kopie; daneben ort.c, erzeugt von code.py
python3 "$s/kern/heiss.py" heiss.s "$C/bin/as65816" $m -o heiss.s.o; o=""
for f in "$s"/start/*.s "$s"/kern/*.s "$s"/haupt/*.s "$s"/spiel/*.s heiss.s bild_heiss.s; do n=$(basename "$f").o; "$C/bin/as65816" $m -D SA1 -I . -o $n --list-file $n.lst "$f"; o="$o $n"; done
for f in "$s"/kern/*.c "$s"/haupt/*.c "$s"/spiel/*.c level.c ort.c; do n=$(basename "$f").o; "$C/bin/cc65816" $m -O2 --speed $i -o $n --list-file $n.lst "$f"; o="$o $n"; done
"$C/bin/ln65816" --rom-code --cstartup=bruchlast --list-file bruchlast.lst -o bruchlast.elf "$s/start/sa1.scm" $o "$C/lib/clib-lc-sd.a"
python3 "$s/werkzeug/rom_bau.py" bruchlast.elf bruchlast.sfc bruchlast_symbole.lua 4096 "$z"
