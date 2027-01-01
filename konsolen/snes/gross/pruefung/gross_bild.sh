#!/bin/sh
# Bilder vergroessert nebeneinander: gross_bild.sh ZIEL.png BILD ...
z=$1; shift; n=$#; i=""; for f in "$@"; do i="$i -i $f"; done
ffmpeg -v error -y $i -filter_complex "$([ $n -gt 1 ] && echo "hstack=inputs=$n," || echo "")scale=iw*3:ih*3:flags=neighbor" "$z"
