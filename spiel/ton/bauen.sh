#!/bin/sh
# Rechnet alle Klaenge und die Musik neu und wandelt sie fuer SNES, PS1 und N64. Dauer rund 1 min.
#   ./bauen.sh            alles bauen und pruefen (Zahlen nach pruefung/, Bilder nach bilder/)
#   ./bauen.sh aufnahme   danach die Hoerproben in bsnes, PCSX-Redux und ares aufnehmen (rund 12 min zusammen, stumm)
# Braucht uv (holt numpy, scipy, matplotlib in einen Zwischenspeicher), cc, die Ketten in ketten/ und Docker (N64).
set -eu
hier=$(cd "$(dirname "$0")" && pwd)
TON_TMP=${TON_TMP:-$(mktemp -d "${TMPDIR:-/tmp}/bruchlast_ton.XXXXXX")}; export TON_TMP PYTHONDONTWRITEBYTECODE=1
py() { uv run -q --no-project --with numpy --with scipy --with matplotlib python "$@"; }
cd "$hier/skript"
py master.py; py musik.py; py snes.py; py ps1.py; py n64.py
mkdir -p ../bilder ../pruefung ../hoerprobe
py pruefen.py ../master ../bilder/master.png ../pruefung/master.csv >/dev/null
py pruefen.py "$TON_TMP/snes_wav" ../bilder/snes.png ../pruefung/snes.csv >/dev/null
py pruefen.py "$TON_TMP/ps1_wav" ../bilder/ps1.png ../pruefung/ps1.csv >/dev/null
py pruefen.py ../n64/roh ../bilder/n64.png ../pruefung/n64.csv >/dev/null
echo "Zwischendateien: $TON_TMP"
[ "${1:-}" = aufnahme ] || exit 0
../probe/partie.sh                                 # kurze Partie mit dem jetzigen Statikkern
i=0
for n in klaenge einsturz titel planung schluss partie; do
    case $i in 0) b=5100;; 1) b=1150;; 2) b=4900;; 3) b=4600;; 4) b=850;; *) b=2150;; esac
    art=verlauf; [ $i = 0 ] && art=klaenge
    ../snes/probe/hoeren.sh $i $b "$TON_TMP/snes_$n.raw" >/dev/null 2>&1
    ../ps1/probe/hoeren.sh $i $b "$TON_TMP/ps1_$n.wav" >/dev/null 2>&1
    ../n64/probe/hoeren.sh $i $b "$TON_TMP/n64_$n.wav" >/dev/null 2>&1
    for k in snes ps1 n64; do
        e=wav; [ $k = snes ] && e=raw
        echo "== $k $n"; py aufnahme.py $art "$TON_TMP/${k}_$n.$e" "../bilder/${k}_$n.png" 48000
        f=""; [ $k = snes ] && f="-f s16le -ar 48000 -ac 2"
        ffmpeg -v error -y $f -i "$TON_TMP/${k}_$n.$e" -b:a 112k "../hoerprobe/${k}_$n.m4a" </dev/null
    done
    i=$((i + 1))
done | tee ../pruefung/aufnahmen.txt
