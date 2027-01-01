#!/bin/bash
# Schneidet die animierten Bilder der README aus den drei Filmen in fertig/. Nach neuen Filmen die Zeiten pruefen.   docs/readme/bauen.sh
set -eu; cd "$(dirname "$0")/../.."; N=fertig/n64-gross/bilder/total-kaputt-64.mp4; P=fertig/ps1-gross/bilder/film.mp4; F=fertig/snes-gross/film.mp4
teil() { ffmpeg -v error -y -ss $2 -t $3 -i $1 -vf "fps=$4,scale=$5:flags=$6,split[a][b];[a]palettegen=max_colors=128:stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" docs/readme/$7.gif; }   # Film ab Dauer Bilder/s Groesse Verfahren Name
teil $N 7.1 8 12 480:360 area n64-hotel & teil $N 50.5 9.5 10 400:300 area n64-hafen &
teil $P 15.5 6.3 12 320:240 neighbor ps1-zu-zweit & teil $P 41 10 10 320:240 neighbor ps1-hafen & teil $F 19.4 6.2 12 256:224 neighbor snes-zu-zweit & wait
