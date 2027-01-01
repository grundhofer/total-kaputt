#!/bin/sh
# messen.sh <ausgabeordner> [Szenen ...] : misst koe_tick in PCSX-Redux (stumm, ohne Fenster), einmal ohne und einmal mit GTE
H=$(cd "$(dirname "$0")/../.." && pwd); O=$1; shift; KT=$H/../../konsolen/ps1/kette
for s in ${*:-1 2 3}; do for g in ohne mit; do A=$O/ps1_${s}_$g; mkdir -p "$A"; Z=""; [ $g = mit ] && Z="-DKOE_GTE"
cat > "$A/bau.mk" <<X
PROG := mess
QUELLEN := $H/koerper.c $H/pruefung/szenen.c $H/pruefung/ps1/mess.c
AUS := $A
OPT := -O2
ZUSATZ_CFLAGS := -w -DST_PROFIL=2 -DKOE_NX=24 -DKOE_NY=12 -DKOE_NZ=12 -DPR_ZEIT -DMESS_SZENE=$s $Z $KOE_EXTRA -I$H -I$H/../kern/include
include $KT/ps1.mk
X
make -s -f "$A/bau.mk" "$A/mess.exe" > "$A/bau.log" 2>&1 || { tail -5 "$A/bau.log"; exit 1; }
echo '{"dauer": 4000, "lesen": [4000], "variablen": {"fertig":"u32","summe_hash":"u32","spitze":"u32","spitze_tick":"u32","ueber_170":"u32","ueber_200":"u32","ticks_an":"u32","mittel":"u32","ram":"u32"}, "pruefen": [{"wert":"fertig == 1"}]}' > "$A/ablauf.json"
python3 "$KT/test/lauf.py" "$A/mess.elf" "$A/ablauf.json" --aus "$A/lauf" --frist 280 > "$A/aus.txt" 2>&1; r=$?
printf "Szene %s %s GTE (%s): " $s $g $r; python3 - "$A" <<'P'
import json,glob,sys
f=[p for p in glob.glob(sys.argv[1]+'/lauf/*.json')]; w=None
for p in f:
    d=json.load(open(p))
    if 'werte' in d: w=list(d['werte'].values())[-1]
print('kein Ergebnis' if not w else 'hash %08x spitze %d (tick %d) mittel %d ueber170 %d ueber200 %d von %d RAM %d'%(w['summe_hash'],w['spitze'],w['spitze_tick'],w['mittel'],w['ueber_170'],w['ueber_200'],w['ticks_an'],w['ram']))
P
done; done
