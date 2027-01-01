#!/bin/sh
# Baut ein ROM. Aufruf: bauen.sh [probe|messung|sa1]   Ergebnis: build/<name>/<name>.sfc
set -eu
hier=$(cd "$(dirname "$0")" && pwd)
C=${BL_CALYPSI:-$hier/../../../ketten/snes/calypsi}
name=${1:-probe}
q=$hier/$name
z=$hier/build/$name
mkdir -p "$z"
[ -x "$C/bin/cc65816" ] || { echo "Calypsi fehlt in $C - siehe LIESMICH.md, einrichten.sh" >&2; exit 1; }

[ ! -f "$q/bilder.py" ] || python3 "$q/bilder.py" "$z"
cd "$z"        # .incbin sucht im aktuellen Ordner
modell="--target=snes --code-model=large --data-model=small"
karte=hirom
if [ -f "$q/SA1" ]; then karte=sa1; modell="$modell -D SA1"; fi     # Datei SA1 = Modul mit SA-1
objekte=""
W=${BL_WLA:-$hier/../../../ketten/snes/pvsneslib/pvsneslib/devkitsnes/bin}
for f in "$q"/*.spc; do                         # Tonprogramme: SPC700 -> <name>.bin
    [ -f "$f" ] || continue
    n=$(basename "$f" .spc)
    "$W/wla-spc700" -q -o "$n.spc.o" "$f"
    printf '[objects]\n%s\n' "$n.spc.o" >"$n.link"
    "$W/wlalink" -b "$n.link" "$n.bin"
done
for f in "$hier"/start/*.s "$q"/*.s; do
    [ -f "$f" ] || continue
    o=$z/$(basename "$f" .s).s.o
    "$C/bin/as65816" $modell -I "$z" -I "$hier/start" -o "$o" --list-file "$o.lst" "$f"
    objekte="$objekte $o"
done
for f in "$q"/*.c $(sed "s|^|$hier/|" "$q/auch" 2>/dev/null); do
    o=$z/$(basename "$f" .c).c.o
    "$C/bin/cc65816" $modell -O2 --speed ${BL_CFLAGS:-} -I "$hier/start" -o "$o" --list-file "$o.lst" "$f"
    objekte="$objekte $o"
done
"$C/bin/ln65816" --target=snes --rom-code --cstartup=bruchlast --list-file "$name.lst" \
    -o "$name.elf" "$hier/start/$karte.scm" $objekte "$C/lib/clib-lc-sd-snes.a"
python3 "$hier/werkzeug/rom_fertig.py" "$name.elf" "$name.sfc" "${name}_symbole.lua" "${ROM_KB:-512}" $karte
