#!/bin/sh
# Kontaktboegen aus den Bildern eines Laufs: bogen.sh ORDNER [SPALTEN] [ZEILEN] [MUSTER]   -> ORDNER/bogen_01.png ...
cd "$1" || exit 2; c=${2:-6}; z=${3:-5}; m=${4:-r*.png}; rm -f bogen_*.png liste.txt; for f in $m; do echo "file '$f'"; done > liste.txt
ffmpeg -v error -y -f concat -safe 0 -i liste.txt -vf "scale=256:224,tile=${c}x${z}:padding=3:color=red" -fps_mode passthrough bogen_%02d.png; rm -f liste.txt; ls bogen_*.png | wc -l
