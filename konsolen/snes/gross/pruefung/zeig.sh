#!/bin/sh
# Auslastung je Lage ansehen: zeig.sh KERN.c LEVEL [ticks x y z ...]
h=$(cd "$(dirname "$0")" && pwd); w=$h/../../../..; k=$1; shift; b=$h/../build/rechner
clang -g -O1 -Wno-everything -DST_PROFIL=1 -I "$w/kern/include" -I "$b" -o "$b/zeig" "$h/zeig.c" "$k" && "$b/zeig" "$@"
