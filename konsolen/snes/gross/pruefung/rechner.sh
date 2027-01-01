#!/bin/sh
# Spielt die acht Level auf dem Rechner. rechner.sh KERN.c [budget level plan]   Ohne Pfad: eigener Kern
set -eu
h=$(cd "$(dirname "$0")" && pwd); w=$h/../../../..; k=$1; shift
b=${BL_BAU:-$h/../build/rechner}; mkdir -p "$b"; [ "$b/level.h" -nt "$h/../level/LISTEN.md" ] && [ "$b/level.h" -nt "$h/level.py" ] || python3 "$h/level.py" c "$b/level.h"
n=$b/lauf_$(basename "$k" .c)
clang -O2 -g -Wall -Wno-dangling-else -Wno-unused -DST_PROFIL=1 ${BL_CFLAGS:-} -I "$w/kern/include" -I "$b" -I "$(dirname "$k")" -o "$n" "$h/lauf.c" "$k"
"$n" "$@"
