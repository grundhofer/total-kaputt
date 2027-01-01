#!/bin/sh
# Laesst die fremde Mess-ROM "hwsuite" (dacolera/playtendo, BSD-3-Clause) in n64pruef laufen und
# vergleicht jede Zeit mit dem Wert, den dieselbe ROM auf einer echten Konsole ergab.
set -eu
hier=$(cd "$(dirname "$0")" && pwd); n64=$(cd "$hier/../../../../ketten/n64" && pwd)
quelle="$n64/quellen/hwtest/tools/hwtest/hwsuite"; bau="$n64/bau/abgleich"
rm -rf "$bau"; mkdir -p "$bau"; cp -R "$quelle/." "$bau/"
patch -s -d "$bau" -p1 < "$hier/hwsuite.patch"
mkdir -p "$bau/filesystem/rp"; echo leer > "$bau/filesystem/rp/leer.txt"
lauf() {
  "$hier/../bauen.sh" "$bau" >/dev/null
  mkdir "$bau/aus-$1"
  "$n64/bin/n64pruef" "$bau/hwsuite.z64" --elf "$bau/build/hwsuite.elf" --skript "$hier/hwsuite.skript" \
    --start pruef_bereit --ram 4 --speicher --aus "$bau/aus-$1" >"$bau/aus-$1/ausgabe.txt" 2>&1 || { tail -5 "$bau/aus-$1/ausgabe.txt"; exit 1; }
  python3 -I "$hier/vergleich.py" "$bau/aus-$1/rdram.bin" "$quelle/console" "$1"
}
lauf rsp,cpu,mem
: > "$bau/teil_rdp.h"; touch "$bau/main.c"
lauf rdp
