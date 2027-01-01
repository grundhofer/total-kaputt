#!/bin/bash
# Baut binutils und GCC (mipsel-none-elf) aus den GNU-Quellen nach ketten/ps1/gcc.
# Einmal noetig, dauert 10 bis 20 Minuten. Braucht nur die Xcode-Werkzeuge.
# Fuer Lesen und Pruefen reicht danach ketten/ps1/gcc; ketten/ps1/bau (3 GB) darf weg.
set -euo pipefail
WURZEL="$(cd "$(dirname "$0")/../../.." && pwd)"
K="$WURZEL/ketten/ps1"; ZIEL="$K/gcc"; KERNE="${KERNE:-8}"
BINUTILS=2.47; GCC=16.2.0; GMP=6.3.0; MPFR=4.2.2; MPC=1.3.1
[ -f "$ZIEL/lib/gcc/mipsel-none-elf/$GCC/libgcc.a" ] && { echo "GCC $GCC ist schon da: $ZIEL"; exit 0; }
mkdir -p "$K/laden" "$K/bau"; cd "$K/laden"
hole() { # Pfad Pruefsumme
  local f="${1##*/}"
  [ -f "$f" ] || curl -sSfL --retry 3 -o "$f" "https://ftp.gnu.org/gnu/$1"
  echo "$2  $f" | shasum -a 256 -c -
}
hole binutils/binutils-$BINUTILS.tar.gz 15f5abd0db9cf8ea116f516a9ce12bc1cefef491ef9e50942868093d8f92a6f3
hole gcc/gcc-$GCC/gcc-$GCC.tar.xz e6738e29597f733270731aa90600f37ffdc045079dfc27ec7e8192cc81085c3e
hole gmp/gmp-$GMP.tar.xz a3c2b80201b89e68616f4ad30bc66aee4927c3ce50e33929ca819d5c43538898
hole mpfr/mpfr-$MPFR.tar.xz b67ba0383ef7e8a8563734e2e889ef5ec3c3b898a01d00fa0a6869ad81c6ce01
hole mpc/mpc-$MPC.tar.gz ab642492f5cf882b74aa0cb730cd410a81edcdbec895183ce930e706c1c759b8
hole sed/sed-4.9.tar.xz 6e226b732e1cd739464ad6862bd1a1aba42d7982922da7a53519631d24975181

cd "$K/bau"
for t in ../laden/binutils-$BINUTILS.tar.gz ../laden/gcc-$GCC.tar.xz; do
  n="$(basename "$t")"; n="${n%.tar.*}"; [ -d "$n" ] || tar xf "$t"
done
for t in gmp-$GMP mpfr-$MPFR mpc-$MPC; do
  z="gcc-$GCC/${t%%-*}"
  [ -d "$z" ] || { mkdir "$z"; tar xf ../laden/$t.tar.* -C "$z" --strip-components 1; }
done
export PATH="$K/bau/sed/bin:$ZIEL/bin:$PATH" MAKEINFO=true

# libgcc braucht GNU sed, das sed von macOS versteht dessen Muster nicht ("Unknown operation" in hardfp.c)
if [ ! -x sed/bin/sed ]; then
  tar xf ../laden/sed-4.9.tar.xz
  (cd sed-4.9 && ./configure --prefix="$K/bau/sed" --disable-nls && make -j"$KERNE" && make install)
fi

if [ ! -x "$ZIEL/bin/mipsel-none-elf-ld" ]; then
  mkdir -p b-binutils && cd b-binutils
  ../binutils-$BINUTILS/configure --target=mipsel-none-elf --prefix="$ZIEL" \
    --disable-multilib --disable-nls --disable-werror --disable-gdb --without-zstd
  make -j"$KERNE"; make install-strip; cd ..
fi
if [ ! -f "$ZIEL/lib/gcc/mipsel-none-elf/$GCC/libgcc.a" ]; then
  mkdir -p b-gcc && cd b-gcc
  ../gcc-$GCC/configure --target=mipsel-none-elf --prefix="$ZIEL" \
    --with-gnu-as --with-gnu-ld --without-isl --without-zstd --disable-nls --disable-threads --disable-shared \
    --disable-libssp --disable-libgomp --disable-libstdcxx-pch --disable-werror \
    --without-headers --disable-hosted-libstdcxx --enable-languages=c,c++
  make -j"$KERNE" all-gcc; make install-strip-gcc
  make -j"$KERNE" all-target-libgcc; make install-strip-target-libgcc
  cd ..
fi
"$ZIEL/bin/mipsel-none-elf-gcc" --version | head -1
