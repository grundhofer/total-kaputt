#!/bin/sh
# takte.sh <ausgabeordner> [Schalter p = Profil, v = vorsichtige Speicherzeiten] [Szenen ...] : uebersetzt fuer MIPS I und zaehlt Takte
# N64: KOE_EXTRA="-DST_PROFIL=3 -DKOE_NX=24 -DKOE_NY=16 -DKOE_NZ=24" voranstellen
H=$(cd "$(dirname "$0")/.." && pwd); O=$1; S=${2:-n}; shift; shift; mkdir -p "$O"; L=/opt/homebrew/opt/llvm/bin/clang
D="-DST_PROFIL=2 -DKOE_NX=24 -DKOE_NY=12 -DKOE_NZ=12 $KOE_EXTRA -DPR_FREI -I$H -I$H/../kern/include"
if [ "$GCC" = 1 ]; then G=$H/../../ketten/ps1/gcc/bin/mipsel-none-elf-gcc; F="-std=gnu99 ${OPT:--O2} -march=r3000 -msoft-float -mno-abicalls -fno-pic -G0 -ffreestanding -fno-strict-aliasing -mno-check-zero-division"
else G=$L; F="--target=mipsel-none-elf -march=mips1 -std=gnu99 ${OPT:--O2} -msoft-float -mno-abicalls -fno-pic -G0 -ffreestanding -mno-check-zero-division -fno-vectorize -fno-slp-vectorize"; fi
$G $F -w $D -c "$H/koerper.c" -o "$O/koe.o" && $G $F -w $D -c "$H/pruefung/szenen.c" -o "$O/sz.o" || exit 1
if [ "$GCC" = 1 ]; then LG=$($G -march=r3000 -msoft-float -print-libgcc-file-name); fi
LD="/opt/homebrew/bin/ld.lld"; [ "$GCC" = 1 ] && LD="$H/../../ketten/ps1/gcc/bin/mipsel-none-elf-ld"
$LD -m $([ "$GCC" = 1 ] && echo elf32elmip || echo elf32ltsmip) -T "$H/../kern/test/mips/karte.ld" -e pr_start "$O/koe.o" "$O/sz.o" $LG -o "$O/koe.elf" || exit 1
[ "$O/r3000" -nt "$H/pruefung/r3000.c" ] || $L -O2 -w "$H/pruefung/r3000.c" -o "$O/r3000"
/opt/homebrew/opt/llvm/bin/llvm-size "$O/koe.o" | tail -1 | awk '{print "Code", $1, "RAM", $3}'
for s in ${*:-0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20}; do printf "Szene %-5s " $s; "$O/r3000" "$O/koe.elf" $s $S; done
