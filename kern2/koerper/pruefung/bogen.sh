#!/bin/sh
# Bilderbogen und Film einer Szene: bogen.sh <szene> <von> <bis> <schritt> [PS1|N64] ; Ziel: koerper/bilder/
set -e; H=$(cd "$(dirname "$0")/.." && pwd); P=${5:-PS1}; T=${TMPDIR:-/tmp}/koe_bogen_$$; mkdir -p "$T/b" "$H/bilder"
[ "$P" = N64 ] && D="-DST_PROFIL=3" || D="-DST_PROFIL=2 -DKOE_NX=24 -DKOE_NY=12 -DKOE_NZ=12"
/opt/homebrew/opt/llvm/bin/clang -O2 -w $D $KOE_EXTRA -DPR_MELDEN -I"$H" -I"$H/../kern/include" "$H/koerper.c" "$H/pruefung/szenen.c" "$H/pruefung/film.c" -lm -o "$T/film"
"$T/film" "$1" "$T/b" "$2" "$3" "$4"
N=$(ls "$T/b" | wc -l); Z=$(( (N + 3) / 4 ))
ffmpeg -y -loglevel error -pattern_type glob -i "$T/b/*.ppm" -vf "scale=480:-1,tile=4x$Z" -frames:v 1 "$H/bilder/$1$6.png"
[ -n "$FILM" ] && "$T/film" "$1" - | ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s 640x360 -r 30 -i - -t ${FILM} -pix_fmt yuv420p -crf 21 -an "$H/bilder/$1$6.mp4"
rm -rf "$T"
