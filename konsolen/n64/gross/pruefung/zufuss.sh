#!/bin/sh
# Pruefungen "Zu Fuss" gegen die fertige ROM. Bilder, Messwerte, Protokolle: build/zufuss/<Name>/
#   zufuss.sh [--ram 4] [h1 ...]     die Skripte zf_*.skript (nur Controllertasten), danach dieselben Eingriffe auf dem Mac: gleiche Pruefsummen
# Skripte neu machen, noetig nach jeder Aenderung an Figur, Haeusern oder Ablauf, drei Schritte, nur der mittlere braucht den Emulator:
#   zufuss.sh vor h1 h2 ...     Plaene (zufuss_plaene.mjs) in Laufplaene fuer den Piloten in der ROM umsetzen: pruefung/plan/<Name>.skript
#   zufuss.sh pilot h1 ...      der Pilot laeuft sie ab und schreibt seine Tasten ins Protokoll
#   zufuss.sh nach h1 ...       daraus zf_<Name>.skript
set -eu; H=$(cd "$(dirname "$0")" && pwd); G=$(cd "$H/.." && pwd); R=$(cd "$G/../../.." && pwd); A=$G/build/zufuss; mkdir -p "$A" "$H/plan"; r=0; RAM=; ART=; PATH="$PATH:/opt/homebrew/bin"
case "${1:-}" in vor|pilot|nach) ART=$1; shift;; esac
case $ART in
vor) for q in "$@"; do node "$H/zufuss.mjs" plan $q > "$H/plan/$q.skript"; done; exit;;
nach) for q in "$@"; do { echo "# Zu Fuss, Plan $q, nur Controllertasten. Erzeugt von zufuss.sh nach, nicht von Hand aendern"; node "$H/zufuss.mjs" tasten $q "$A/$q/protokoll.txt"; } > "$H/zf_$q.skript"; done; exit;; esac
[ "${1:-}" != --ram ] || { RAM="--ram $2"; shift 2; }; export H R A RAM ART; cp "$G/spiel.z64" "$A/spiel.z64"; cp "$G/build/spiel.elf" "$A/spiel.elf"
[ $# -gt 0 ] || set -- $(cd "$H" && ls zf_*.skript | sed 's/^zf_//;s/\.skript$//')
cat > "$A/eins.sh" <<'X'
q=$1; rm -rf "$A/$q"; S=$H/zf_$q.skript; [ -z "$ART" ] || S=$H/plan/$q.skript
"$H/emu.sh" "$R/ketten/n64/bin/n64pruef" "$A/spiel.z64" --elf "$A/spiel.elf" --skript "$S" --start pruef_bereit --aus "$A/$q" --max-sekunden 550 $RAM > "$A/$q.txt" 2>&1; e=$?; echo "$q: Rueckgabe $e, $(tail -1 "$A/$q.txt" | cut -c1-120)"; exit $e
X
printf '%s\n' "$@" | xargs -P 4 -I% sh "$A/eins.sh" % || r=1
[ -n "$ART" ] || { for q in "$@"; do ! grep -q '^TAT .* E ' "$A/$q/protokoll.txt" || echo "$A/$q/protokoll.txt"; done > "$A/liste"; [ ! -s "$A/liste" ] || xargs "$H/spiel/mac.sh" nach < "$A/liste" || r=1; }
[ $r = 0 ] && echo "ALLES GUT" || echo "FEHLER"; exit $r
