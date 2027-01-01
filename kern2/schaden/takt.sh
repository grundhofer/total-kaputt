#!/bin/sh
# takt.sh PS1|N64 <100*Level+10*Zeitlage+Weg> ...: Takte je Spieltakt (1/30 s) im Zaehlmodell R3000. PS1: 1.129.000 Takte je Spieltakt vorhanden. N64: 3.125.000, Modell ohne VR4300-Speicherzeiten, also nur Groessenordnung.
h=$(cd "$(dirname "$0")" && pwd); g=$h/..; p=$1; shift; o=$(mktemp -d); trap 'rm -rf "$o"' EXIT; L=/opt/homebrew/opt/llvm/bin
node "$g/level/erzeuge.mjs" "$o" > /dev/null
if [ "$p" = PS1 ]; then D="-DST_PROFIL=2 -DST_NX=24 -DKOE_NX=24 -DKOE_NY=12 -DKOE_NZ=12"; t=ps1; else D="-DST_PROFIL=3 -DKOE_NX=24 -DKOE_NY=16 -DKOE_NZ=24"; t=n64; fi
n=0; for f in "$g/koerper/koerper.c" "$g/kern/src/statik.c" "$g/level/level.c" "$g/level/uebergabe.c" "$o/level_$t.c" "$h/schaden.c" "$h/takt.c"; do n=$((n+1)); $L/clang --target=mipsel-none-elf -march=mips1 -std=gnu99 -O2 -msoft-float -mno-abicalls -fno-pic -G0 -ffreestanding -mno-check-zero-division -fno-vectorize -fno-slp-vectorize -w $D -include "$g/level/haerte.h" -I"$g/koerper" -I"$g/kern/include" -I"$g/kern/src" -I"$g/level" -I"$h" -c "$f" -o "$o/$n.o" || exit 1; done
/opt/homebrew/bin/ld.lld -m elf32ltsmip -T "$g/kern/test/mips/karte.ld" -e pr_start "$o"/?.o -o "$o/x.elf" || exit 1; $L/clang -O2 -w "$h/r3000.c" -o "$o/r3000" || exit 1
for s in "$@"; do for f in m_alles m_statik m_uebergabe m_koerper m_folge; do printf "%s %s %-12s " $p $s $f; FUNK=$f "$o/r3000" "$o/x.elf" $s | sed 's/ stapel.*//'; done; done
