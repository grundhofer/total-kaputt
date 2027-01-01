#!/bin/sh
# daten/ton/*.wav rechnen und nach daten/kleid/*.wav64 (VADPCM, wie die uebrigen Klaenge). Nur noetig, wenn toene_kleid.py geaendert wurde
set -eu; G=$(cd "$(dirname "$0")/.." && pwd); P=$(cd "$G/../../.." && pwd); python3 "$G/werkzeuge/toene_kleid.py"
docker run --rm --network none -u "$(id -u):$(id -g)" -v "$P:/arbeit" -w "/arbeit${G#"$P"}" bruchlast-n64:1 sh -c 'A=$(command -v audioconv64 || echo $N64_INST/bin/audioconv64); $A --wav-compress 1 --wav-loop false -o daten/kleid daten/ton/*.wav'
rm -rf "$G/daten/ton"; ls -l "$G"/daten/kleid/*.wav64
