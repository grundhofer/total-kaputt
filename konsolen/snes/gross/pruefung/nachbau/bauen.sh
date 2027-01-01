#!/bin/sh
# Baut den Nachbau des Spiels fuer den Rechner aus den Quellen des ROMs: bauen.sh ZIEL. Vorher ./bauen.sh (plan.h, blick.bin, vektoren.bin, Saetze)
set -eu
h=$(cd "$(dirname "$0")" && pwd); s=$h/../..; w=$s/../../..; z=$1; b=$s/build/spiel; t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
cp "$s"/spiel/*.c "$s"/spiel/*.h "$s"/kern/*.c "$s"/kern/*.h "$h"/nachbau.h "$h"/spieler_snes.c "$t"; rm -f "$t"/spiel.c "$t"/klang.c
sed -E -e 's/^#define A_BLICK .*/#define A_BLICK ((uintptr_t)BLICK_)/' -e 's/^#define A_VEKTOREN .*/#define A_VEKTOREN ((uintptr_t)VEKT)/' \
  -e 's/^#define (A_[A-Z0-9_]+) 0x.*/#define \1 ((uintptr_t)LEERTAB)/' -e 's/^#define (B_[A-Z]+) (0x[0-9a-f]+)/#define \1 ((uintptr_t)R40 + \2)/' \
  -e 's/^#define (D_[A-Z0-9]+) .*0x0000([0-9a-f]+)UL\)/#define \1 (*(uint16_t *)(DP + 0x\2))/' "$b/plan.h" > "$t/plan.h"
cd "$t"
sed -i '' -E -e 's/^#define SATZ_ADR\(l\).*/#define SATZ_ADR(l) ((uintptr_t)HAEUSER + (l) * SATZ_GR)/' \
  -e 's/0x410000UL \+ A_BRIEF/A_BRIEF/; s/0x410000UL \+ A_BLOCK/A_BLOCK/; s/0x400000UL \+ B_LK/B_LK/' -e 's/\((uint8_t|uint16_t|int16_t) \*\)0x([0-9A-Fa-f]+)/((\1 *)(R40 + 0x\2))/g; s/\*\(uint16_t \*\)\(0xEA00 \+ i\)/*(uint16_t *)(R40 + 0xEA00 + i)/' \
  -e 's/\(u8 \*\)0xE880/(u8 *)(R41 + 0xE880)/; s/^#define A_BRIEF .*/#define A_BRIEF ((uintptr_t)R41 + 0xEC00)/; s/^#define A_BLOCK .*/#define A_BLOCK ((uintptr_t)R41 + 0xF000)/' \
  -e 's/\*\(const __far uint16_t \*\)\(\(\(uint32_t\)ORT[^;]*;/0;/; s/\*\(volatile __far uint8_t \*\)\(0x000002UL \+ TB_ADR\)/LEERTAB[0]/' \
  -e 's/FERN16\(0x000700UL \+ \(n\)\)/(*(uint16_t *)(IRAM + (n)))/; s/^#define (RING|LAD|BRAND|DING)_ADR +0x40([0-9a-f]+)UL/#define \1_ADR ((uintptr_t)R40 + 0x\2)/' \
  -e 's/\*\(volatile (__far )?uint8_t \*\)0x0000b[cf]UL/LEERTAB[0]/g' -e 's/^static (int8_t au_x.*) static (uint8_t au_z.*) static (uint16_t au_n)/\1 \2 \3/' *.c bruecke.h welt.h austausch.h spielarten.h
sed -i '' -E -e 's/^extern s32 mul16.*//; s/^extern s16 div16.*//' welt.h bruecke.c
clang -std=gnu11 -O2 -w ${BL_CFLAGS:-} -DST_PROFIL=1 -DBL_ASM=0 -I . -I "$w/kern/include" -c -o kern.o statik_snes.c
clang -std=gnu11 -O2 -w ${BL_CFLAGS:-} -DST_PROFIL=1 -DBL_ASM=0 -include nachbau.h -I . -I "$w/kern/include" -I "$w/spiel/ton" -I "$w/spiel/ton/snes" -o "$z" $(ls *.c | grep -v statik_snes.c) kern.o -lm
