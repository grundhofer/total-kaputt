#!/bin/bash
# Richtet die ganze Kette unter ketten/ps1/ ein. Was schon da ist, bleibt stehen. Kein Homebrew noetig.
# GCC wird aus den GNU-Quellen gebaut (gcc-bauen.sh), alles andere kommt fertig von den Projektseiten.
set -euo pipefail
HIER="$(cd "$(dirname "$0")" && pwd)"; K="$(cd "$HIER/../../.." && pwd)/ketten/ps1"
mkdir -p "$K/laden"; cd "$K/laden"
passt() { [ -f "$1" ] && [ "$(shasum -a 256 "$1" | cut -d' ' -f1)" = "$2" ]; } # Datei Pruefsumme
sicherung() { # Datei: eigene Kopie aus dem Release werkzeuge-1 von SICHERUNG_REPO=name/repo, braucht gh (angemeldet)
  [ -n "${SICHERUNG_REPO:-}" ] || return 1
  echo "Original fehlt oder ist neuer, nehme die Sicherung: $1" >&2
  gh release download werkzeuge-1 -R "$SICHERUNG_REPO" -p "$1" -O "$1" --clobber
}
hole() { # Adresse Datei Pruefsumme [gesichert]
  passt "$2" "$3" || curl -sSfL --retry 3 -o "$2" "$1" || [ -n "${4:-}" ]
  passt "$2" "$3" || { [ -n "${4:-}" ] && sicherung "$2"; } || true
  passt "$2" "$3" || { echo "Pruefsumme falsch: $2" >&2; exit 1; }
}

"$HIER/gcc-bauen.sh"

# Emulator PCSX-Redux mit OpenBIOS (https://github.com/pcsx-redux/pcsx-redux, Stand dfb1395d vom 30.12.2026).
# Aeltere Staende verschwinden irgendwann vom Verteiler: dann hilft nur eine eigene Kopie. Neuere nennt
# https://distrib.app/storage/manifests/pcsx-redux/dev-macos-arm/manifest.json
R=PCSX-Redux-dfb1395d-Arm.dmg
hole https://distrib.app/storage/assets/948/9a5/c3a/827766649d557596bac1dc3281ce38767ae50848e60cbc725c49570/$R $R \
  269881e742be7fca94654a44d539654a802a9876348bae3e79a84393cf708195 gesichert
if [ ! -d "$K/redux/PCSX-Redux.app" ]; then
  M="$(mktemp -d)"; hdiutil attach -quiet -readonly -nobrowse -mountpoint "$M" $R
  mkdir -p "$K/redux"; cp -R "$M/PCSX-Redux.app" "$K/redux/"; hdiutil detach -quiet "$M"; rmdir "$M"
fi

# CD-Abbilder
hole https://github.com/Lameguy64/mkpsxiso/releases/download/v2.30/mkpsxiso-2.30-Darwin.zip mkpsxiso-2.30-Darwin.zip \
  a64d4d57d78ce57cd810a6a044602ce3cf1b552ca7c7e8675518f554206e0b49
[ -d "$K/mkpsxiso" ] || { mkdir "$K/mkpsxiso"; tar xf mkpsxiso-2.30-Darwin.zip -C "$K/mkpsxiso" --strip-components 1; }

# nugget: Messprogramme mit Vergleichswerten von echten Konsolen, dazu die Quellen von OpenBIOS (MIT)
if [ ! -d "$K/nugget" ]; then
  git clone -q https://github.com/pcsx-redux/nugget.git "$K/nugget"
  git -C "$K/nugget" checkout -q 3e90e8841c54506bb0db091b586bd1f3a8000d4d
  git -C "$K/nugget" submodule update -q --init third_party/libcester
fi

# Gegenprobe: libretro-Kerne. Dort liegt nur der Stand von heute, der benutzte kommt aus der Sicherung. Ohne sie bleibt der heutige
mkdir -p "$K/gegenprobe/system" "$K/gegenprobe/leer"; cd "$K/gegenprobe"
for c in mednafen_psx:fe97894e844d82cf6ff66e5ddd9e4d110b6023135b05f168c2eb0efd078213d2 \
  swanstation:55b9dca53fa66372c174c9cfd0199ffe9926868e4066158ac7f511491b6440e7; do
  z=${c%%:*}_libretro.dylib.zip; [ -f ${z%.zip} ] && continue
  curl -sSfLO --retry 3 https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/$z || true
  passt $z ${c##*:} || sicherung $z || echo "ACHTUNG: $z ist der heutige Stand, nicht der benutzte" >&2
  tar xf $z
done
B="$K/redux/PCSX-Redux.app/Contents/Resources/share/pcsx-redux/resources/openbios.bin"
[ -f system/scph1001.bin ] || cp "$B" system/scph1001.bin   # OpenBIOS unter dem Namen, den swanstation sucht
echo "Kette vollstaendig: $K"
