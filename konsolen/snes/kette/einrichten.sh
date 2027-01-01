#!/bin/sh
# Richtet die SNES-Kette in ketten/snes/ ein (Apple Silicon). Ohne sudo, ohne Homebrew-Aufruf.
# Vorhanden sein muessen: gh (angemeldet), git, Xcode-Werkzeuge, python3, SDL2 und Rosetta 2.
# Vorhandene Teile bleiben unberuehrt.
set -eu
hier=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$hier/../../../ketten/snes"
Z=$(cd "$hier/../../../ketten/snes" && pwd)
mkdir -p "$Z/laden"

laden() { # Projekt Version Datei SHA-256
    [ -f "$Z/laden/$3" ] || gh release download "$2" -R "$1" -p "$3" -D "$Z/laden"
    echo "$4  $Z/laden/$3" | shasum -a 256 -c -
}

if [ ! -x "$Z/calypsi/bin/cc65816" ]; then
    f=calypsi-65816-5.19.pkg
    laden hth313/Calypsi-tool-chains 5.19 $f a3c544e30ba5ece3f8a8c39410ab2fa63162a87c98688b2a1e8bc3794ed31772
    t=$(mktemp -d "$Z/laden/calypsi.XXXXXX")
    pkgutil --expand "$Z/laden/$f" "$t/x"           # nur auspacken, nicht installieren
    (cd "$t" && gunzip -c x/Payload | cpio -id --quiet)
    mv "$t/usr/local/lib/calypsi-65816-5.19" "$Z/calypsi"
    echo "Auspackreste in $t koennen weg"
fi

if [ ! -x "$Z/mesen/kopflos/Mesen" ]; then
    f=Mesen_2.2.1_macOS_ARM64_AppleSilicon.zip
    laden nesdev-org/Mesen2 2.2.1 $f 9c230cc25ad0bae79fed810c9eeb21c1c507b96b1ce795bbd22ca4331ffb6e48
    mkdir -p "$Z/mesen/kopflos"
    unzip -q -o "$Z/laden/$f" -d "$Z/mesen"
    unzip -q -o "$Z/mesen/Mesen.app.zip" -d "$Z/mesen"
    cp "$Z"/mesen/Mesen.app/Contents/MacOS/Mesen "$Z"/mesen/Mesen.app/Contents/MacOS/*.dylib "$Z/mesen/kopflos/"
    # settings.json neben dem Programm: Mesen bleibt in diesem Ordner und fragt nichts
    echo '{}' >"$Z/mesen/kopflos/settings.json"
fi

if [ ! -x "$Z/pvsneslib/pvsneslib/devkitsnes/bin/wla-spc700" ]; then
    f=pvsneslib_480_64b_darwin_release.zip
    laden alekmaul/pvsneslib 4.8.0 $f 9677aa5b31a9ac5c166ca91faab1acad553bca0f4a779b322082f8eb7564b87c
    unzip -q -o "$Z/laden/$f" -d "$Z/pvsneslib"
fi

if [ ! -x "$Z/bsnes/zweitmeinung" ]; then            # Gegenprobe, wird aus dem Quelltext gebaut
    if [ ! -d "$Z/bsnes-src/bsnes" ]; then
        git clone -q https://github.com/bsnes-emu/bsnes "$Z/bsnes-src/bsnes"
        git -C "$Z/bsnes-src/bsnes" -c advice.detachedHead=false checkout -q 11fa5e7608b6cc887d900541feef38a5947a8c6f
        git -C "$Z/bsnes-src/bsnes" apply "$hier/werkzeug/bsnes_wram.patch"
    fi
    make -C "$Z/bsnes-src/bsnes/bsnes" -j8 target=libretro binary=library local=false platform=macos >"$Z/laden/bsnes-bau.log" 2>&1
    mkdir -p "$Z/bsnes"
    cp "$Z/bsnes-src/bsnes/bsnes/out/bsnes_libretro.dylib" "$Z/bsnes/"
    clang -O1 -I"$Z/bsnes-src/bsnes/bsnes/target-libretro" -o "$Z/bsnes/zweitmeinung" "$hier/werkzeug/zweitmeinung.c"
fi
"$Z/calypsi/bin/cc65816" --version
echo "Fertig. Jetzt: $hier/bauen.sh && $hier/pruefen.sh"
