#!/bin/sh
# Baut kern.c mit 816-tcc (PVSnesLib, HiROM + FastROM) und misst last_c/last_c2 in Mesen.
set -eu
hier=$(cd "$(dirname "$0")" && pwd)
kette=$hier/../..
export PVSNESLIB_HOME=${PVSNESLIB_HOME:-$(cd "$kette/../../../ketten/snes/pvsneslib/pvsneslib" && pwd)}
z=$kette/build/tcc
mkdir -p "$z/tcc"
cp "$hier/main.c" "$z/tcc/main.c"
cp "$hier/../kern.c" "$hier/../kern.h" "$z/"
cat >"$z/Makefile" <<'M'
export ROMNAME := tcc
HIROM := 1
FASTROM := 1
SRC := tcc
include $(PVSNESLIB_HOME)/devkitsnes/snes_rules
.PHONY: all
all: $(ROMNAME).sfc
M
make -C "$z" >"$z/bau.log" 2>&1 || { tail -20 "$z/bau.log" >&2; exit 1; }
# WLA-Symboldatei -> Lua-Tabelle
awk 'BEGIN { print "return {" }
     length($1) == 8 && $2 ~ /^[a-z][a-z_0-9]*$/ { printf "  [\"%s\"]={0x%s,0},\n", $2, $1 }
     END { print "}" }' "$z/tcc.sym" >"$z/tcc_symbole.lua"
"$kette/pruefen.sh" tcc "$hier/pruefplan.lua"
