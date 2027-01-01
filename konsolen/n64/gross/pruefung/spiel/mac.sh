#!/bin/sh
# Spielkern ohne Anzeige auf dem Mac bauen und laufen lassen. Aufrufe siehe mac.c; UBSAN=1 mit Pruefern
set -eu; H=$(cd "$(dirname "$0")" && pwd); G=$H/../..; T=$(mktemp -d)
[ -n "${UBSAN:-}" ] && F="-O1 -g -fsanitize=undefined,address -fno-sanitize-recover=all" || F=-O2

/opt/homebrew/opt/llvm/bin/clang $F -w -std=gnu2x -DST_PROFIL=3 ${KZUS:-} -include "$G/quelle/ue_haken.h" -include "$G/level/haerte.h" -I"$G/../../../kern2/kern/include" -I"$G/kern" -I"$G/level" -I"$G/quelle" \
  "$G/kern/statik.c" "$G/kern/koerper.c" "$G/level/level.c" "$G/level/level_n64.c" "$G/level/zufuss_level.c" "$G/quelle/raum.c" "$G/level/uebergabe.c" "$G/quelle/abriss.c" "$G/quelle/haus.c" "$G/quelle/stahl.c" "$G/quelle/schaden.c" "$G/level/schaden_level.c" "$H/mac.c" -lm -o "$T/spiel"
set +e; "$T/spiel" "$@"; r=$?; rm -rf "$T"; exit $r
