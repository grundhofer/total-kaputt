#!/bin/sh
# Richtet die N64-Kette in ketten/n64/ ein. Wiederholbar: vorhandene Teile bleiben stehen.
# Braucht: Docker, git, curl, cmake, ninja und die Xcode-Werkzeuge. Netz nur beim ersten Lauf.
# Anderer Zielordner (zum Testen): N64_ZIEL=/pfad einrichten.sh
set -eu
hier=$(cd "$(dirname "$0")" && pwd); projekt=$(cd "$hier/../../.." && pwd)
ziel=${N64_ZIEL:-$projekt/ketten/n64}
for w in docker git curl cmake ninja; do command -v $w >/dev/null || { echo "fehlt: $w" >&2; exit 2; }; done
mkdir -p "$ziel/laden" "$ziel/quellen" "$ziel/bau" "$ziel/bin"; cd "$ziel"

holen() {  # Ordner Adresse Stand
  [ -d "quellen/$1/.git" ] || {
    git init -q "quellen/$1"; git -C "quellen/$1" remote add origin "$2"
    git -C "quellen/$1" fetch -q --depth 1 origin "$3"; git -C "quellen/$1" checkout -q FETCH_HEAD; }
  [ "$(git -C "quellen/$1" rev-parse HEAD)" = "$3" ] || { echo "$1 steht nicht auf $3" >&2; exit 1; }
}
holen libdragon https://github.com/DragonMinded/libdragon.git 39d0d6096130836a65710da6730290701d060272  # Zweig preview
holen tiny3d https://github.com/HailToDodongo/tiny3d.git 62977c0ee9a93e98987c98c53e6fa3827d8d5511
holen ares https://github.com/ares-emulator/ares.git 0aafd85789215e84e1e43415c07d4c88461b7899           # v148

# Messwerte einer echten Konsole samt Mess-ROM, nur fuer abgleich/
[ -d quellen/hwtest/.git ] || {
  git clone -q --filter=blob:none --no-checkout https://github.com/dacolera/playtendo.git quellen/hwtest
  git -C quellen/hwtest sparse-checkout set tools/hwtest
  git -C quellen/hwtest checkout -q 85627edfc7bca355357ae370452dd47f7f765557; }

# Compiler: fertiges Paket des libdragon-Projekts. Es liegt unter einer "fortlaufenden" Adresse;
# gibt es dort eine neuere Fassung oder keine mehr, hilft nur eine eigene Kopie. SICHERUNG_REPO=name/repo holt sie aus dessen Release werkzeuge-1 (braucht gh, angemeldet).
deb=laden/gcc-toolchain-mips64-arm64.deb
summe=271a6f10c891b316a4e47959698cc7d9a8da1261ca3aa13edea0c82de22bc4b4
passt() { [ -f $deb ] && [ "$(shasum -a 256 $deb | cut -d' ' -f1)" = $summe ]; }
passt || curl -fL --retry 3 -o $deb \
  https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-arm64.deb || true
passt || [ -z "${SICHERUNG_REPO:-}" ] || { echo "Original fehlt oder ist neuer, nehme die Sicherung" >&2
  gh release download werkzeuge-1 -R "$SICHERUNG_REPO" -p "${deb##*/}" -O $deb --clobber || true; }
passt || { echo "Pruefsumme von $deb passt nicht: Original fehlt oder ist neuer" >&2; exit 1; }

printf '*\n!%s\n!quellen/libdragon\n!quellen/tiny3d\n' $deb > .dockerignore
docker build -q -t bruchlast-n64:1 -f "$hier/docker/Dockerfile" .

# Die PIF-ROMs in ares stammen von Nintendo: weg damit, n64pruef braucht sie nicht.
rm -f "quellen/ares/ares/System/Nintendo 64/"pif.*.rom "quellen/ares/mia/Firmware/Nintendo 64/"pif.*.rom
patch="$hier/emulator/ares-v148.patch"
if git -C quellen/ares apply --check "$patch" 2>/dev/null; then git -C quellen/ares apply "$patch"
elif ! git -C quellen/ares apply --check -R "$patch" 2>/dev/null; then
  echo "quellen/ares weicht vom Flicken ab. Ordner loeschen und neu starten." >&2; exit 1; fi

cmake -S quellen/ares -B bau/ares -G Ninja -DCMAKE_BUILD_TYPE=Release -DARES_CORES=n64 \
  -DARES_ENABLE_LIBRASHADER=OFF -DARES_ENABLE_CHD=OFF -DENABLE_CCACHE=OFF -DZUSATZ="$hier/emulator" >bau/cmake.txt 2>&1 \
  || { tail -20 bau/cmake.txt >&2; exit 1; }
ninja -C bau/ares n64pruef >bau/ninja.txt 2>&1 || { tail -30 bau/ninja.txt >&2; exit 1; }
ln -sf ../bau/ares/n64pruef/n64pruef bin/n64pruef
echo "fertig: $ziel"
