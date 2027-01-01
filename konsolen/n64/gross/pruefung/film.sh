#!/bin/sh
# Film aus der ROM: film.sh ZIEL.mp4 SKRIPT:VON:BIS ...     VON und BIS sind VI-Bilder des Tastenskripts. Jedes zweite VI ein Bild (rund 30 je s), Ton aus demselben Lauf.
# Braucht emulator/n64pruef und ffmpeg, laeuft auf dem Mac. Zwei Laeufe zugleich (ZUGLEICH=N)
set -eu; export LC_ALL=C; H=$(cd "$(dirname "$0")" && pwd); G=$(cd "$H/.." && pwd); Z=$1; shift; A=$G/build/film; rm -rf "$A"; mkdir -p "$A"; export H G A
M=$G/../../../ketten/n64/bau/ares/n64pruef/libMoltenVK.dylib; [ ! -f "$M" ] || export GRANITE_VULKAN_LIBRARY="$(cd "$(dirname "$M")" && pwd)/libMoltenVK.dylib"
cp "$G/spiel.z64" "$A/spiel.z64"; cp "$G/build/spiel.elf" "$A/spiel.elf"
cat > "$A/eins.sh" <<'E'
nr=${1%%=*}; q=${1#*=}; s=${q%%:*}; r=${q#*:}; von=${r%%:*}; bis=${r#*:}; T=$A/$nr; mkdir -p "$T"
[ -f "$s" ] || s=$H/$s.skript
{ grep -v '^#' "$s" | grep -v ' ende$\| bild \| erwarte \| lies ' | awk -v b="$bis" '$1 < b'; i=$von; while [ $i -lt $bis ]; do echo "$i bild f"; i=$((i + 2)); done; echo "$((bis + 2)) ende"; } | sort -s -n -k1,1 > "$T/s.skript"
"$H/emu.sh" "$G/emulator/n64pruef" "$A/spiel.z64" --elf "$A/spiel.elf" --skript "$T/s.skript" --start pruef_bereit --aus "$T/aus" --ton --max-sekunden 1500 > "$T/aus.txt" 2>&1 || { tail -3 "$T/aus.txt"; exit 1; }
l=$(((bis - von) / 2)); ab=$(awk "BEGIN{print $von / 59.8261}"); d=$(awk "BEGIN{print $l * 2 / 59.8261}")
ffmpeg -loglevel error -y -framerate 29.913 -pattern_type glob -i "$T/aus/*-f.png" -ss "$ab" -t "$d" -i "$T/aus/ton.wav" -vf "scale=960:720:flags=neighbor,format=yuv420p" -af "aresample=48000,afade=t=in:d=0.15,afade=t=out:st=$(awk "BEGIN{print $d - .3}"):d=0.3" -r 30 -c:v libx264 -crf 21 -preset medium -c:a aac -b:a 160k -shortest "$T.mp4"
rm -rf "$T/aus"; echo "$q: $d s"
E
i=10; for q in "$@"; do echo "$i=$q"; i=$((i + 1)); done | xargs -P "${ZUGLEICH:-2}" -I% sh "$A/eins.sh" %
for f in "$A"/??.mp4; do echo "file '$f'"; done > "$A/liste"; ffmpeg -loglevel error -y -f concat -safe 0 -i "$A/liste" -c copy -movflags +faststart "$Z"; ffprobe -v error -show_entries format=duration,size -of csv=p=0 "$Z"
