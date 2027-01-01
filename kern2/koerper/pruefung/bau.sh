#!/bin/sh
# bau.sh <ausgabeordner> <PS1|N64> <nativ|ubsan> : Pruefprogramme uebersetzen (pruefe_*, stoer_*)
H=$(cd "$(dirname "$0")/.." && pwd); O=$1; mkdir -p "$O"
[ "$2" = N64 ] && D="-DST_PROFIL=3" || D="-DST_PROFIL=2 -DKOE_NX=24 -DKOE_NY=12 -DKOE_NZ=12"
[ "$3" = ubsan ] && F="-O1 -g -fsanitize=undefined,address -fno-sanitize-recover=all" || F="-O2"
for p in pruefe stoer; do
/opt/homebrew/opt/llvm/bin/clang -std=gnu99 -w $F $D $KOE_EXTRA -DPR_MELDEN -I"$H" -I"$H/../kern/include" "$H/koerper.c" "$H/pruefung/szenen.c" "$H/pruefung/$p.c" -lm -o "$O/${p}_$2_$3" || exit 1; done
/opt/homebrew/opt/llvm/bin/clang -std=gnu99 $F $D $KOE_EXTRA -Wall -Wextra -Wno-misleading-indentation -I"$H" -I"$H/../kern/include" "$H/koerper.c" "$H/../kern/src/statik.c" "$H/pruefung/verbund.c" -o "$1/verbund_$2_$3"
