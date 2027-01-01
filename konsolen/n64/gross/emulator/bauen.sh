#!/bin/sh
# Pruefprogramm und Fenster mit EEPROM und zweitem Pad. Die Quellen liegen in fertig/n64-gross/emulator.
# Ergebnis: emulator/n64pruef, emulator/fenster. Braucht den fertigen ares-Kern (konsolen/n64/kette/einrichten.sh). Neue Schalter: --eeprom DATEI; im Skript halte2, tippe2, stick2, pad2 an|aus
set -eu
H=$(cd "$(dirname "$0")" && pwd); P=$(cd "$H/../../../.." && pwd); Q=$P/ketten/n64/quellen/ares; B=$P/ketten/n64/bau/ares; T=$H/../build/emulator; mkdir -p "$T"
D=$Q/.deps/ares-deps-macos-universal/lib; V=$Q/ares/n64/vulkan/parallel-rdp
cp "$P/fertig/n64-gross/emulator/"*.[ch]pp "$T/"
eins() { clang++ -O3 -DNDEBUG -std=c++20 -flto=thin -march=native -fwrapv -fno-char8_t -fno-strict-aliasing -fvisibility=hidden -fvisibility-inlines-hidden -mmacosx-version-min=11.0 -w \
  -DBUILD_LOCAL -DBUILD_RELEASE -DCORE_N64 -DPROFILE_PERFORMANCE -DSLJIT_HAVE_CONFIG_POST=1 -DSLJIT_HAVE_CONFIG_PRE=1 -DVULKAN "-DMOLTENVK=\"$D/libMoltenVK.dylib\"" \
  "-I$T" "-I$Q" "-I$V/parallel-rdp" "-I$V/volk" "-I$V/vulkan" "-I$V/vulkan-headers/include" "-I$V/util" "-I$Q/thirdparty" "-I$Q/ares" "-isystem$Q/nall" \
  "-F$D" -o "$H/$1" "$T/$1.cpp" $(find "$B/nall/nall/CMakeFiles/nall.dir" -name '*.o') "$B/ares/libares.a" "$B/libco/liblibco.a" "$B/thirdparty/sljit.a" -lz -weak_library "$D/libMoltenVK.dylib" -framework Cocoa "-Wl,-rpath,$D" -Wl,-rpath,@executable_path $2; }
eins n64pruef ""; eins fenster "-framework SDL3"
