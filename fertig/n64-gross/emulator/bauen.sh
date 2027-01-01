#!/bin/sh
# Baut das Fenster gegen den fertigen ares-Kern aus ketten/n64/ (vorher konsolen/n64/kette/einrichten.sh).
set -eu
H=$(cd "$(dirname "$0")" && pwd); P=$(cd "$H/../../.." && pwd); Q=$P/ketten/n64/quellen/ares; B=$P/ketten/n64/bau/ares
D=$Q/.deps/ares-deps-macos-universal/lib; V=$Q/ares/n64/vulkan/parallel-rdp
[ -f "$B/ares/libares.a" ] && [ -d "$D/SDL3.framework" ] || { echo "ares-Kern fehlt: erst $P/konsolen/n64/kette/einrichten.sh" >&2; exit 2; }
clang++ -O3 -DNDEBUG -std=c++20 -flto=thin -march=native -fwrapv -fno-char8_t -fno-strict-aliasing -fvisibility=hidden -fvisibility-inlines-hidden -mmacosx-version-min=11.0 -w \
  -DBUILD_LOCAL -DBUILD_RELEASE -DCORE_N64 -DPROFILE_PERFORMANCE -DSLJIT_HAVE_CONFIG_POST=1 -DSLJIT_HAVE_CONFIG_PRE=1 -DVULKAN "-DMOLTENVK=\"$D/libMoltenVK.dylib\"" \
  "-I$H" "-I$Q" "-I$V/parallel-rdp" "-I$V/volk" "-I$V/vulkan" "-I$V/vulkan-headers/include" "-I$V/util" "-I$Q/thirdparty" "-I$Q/ares" "-isystem$Q/nall" \
  "-F$D" -o "$H/fenster" "$H/fenster.cpp" $(find "$B/nall/nall/CMakeFiles/nall.dir" -name '*.o') \
  "$B/ares/libares.a" "$B/libco/liblibco.a" "$B/thirdparty/sljit.a" -lz -weak_library "$D/libMoltenVK.dylib" -framework SDL3 -framework Cocoa "-Wl,-rpath,$D"
