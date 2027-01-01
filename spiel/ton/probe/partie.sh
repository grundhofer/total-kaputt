#!/bin/sh
# Erzeugt partie.h: eine kurze Partie, vom echten Statikkern gerechnet (kern2/kern/src, haeuser/erzeugt werden nur gelesen).
set -eu
hier=$(cd "$(dirname "$0")" && pwd); P=$(cd "$hier/../../.." && pwd); T=${TON_TMP:-$(mktemp -d)}
cc -std=c99 -O2 -Wall -Wextra -Wno-comment -DST_PROFIL=2 -I"$P/kern2/kern/include" -I"$P/kern2/kern/src" -I"$P/haeuser/erzeugt" -o "$T/partie" "$hier/partie.c" "$P"/kern2/kern/src/*.c "$P/haeuser/erzeugt/haeuser.c"
"$T/partie" >"$T/partie.h"; cp "$T/partie.h" "$hier/partie.h"
