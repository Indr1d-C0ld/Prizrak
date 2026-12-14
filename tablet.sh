#!/bin/bash
# Avvio facoltativo di Prizrak con gli MFD sul tablet. I parametri dopo -- vanno al gioco.
set -euo pipefail
cd "$(dirname "$0")"
base="$PWD/tools/deps"
build="$PWD/engine/build-mfd"
export PATH="$base/cmake/bin:$base/ninja:$PATH"
cmake -S engine -B "$build" -G Ninja -DCMAKE_MAKE_PROGRAM="$base/ninja/ninja" \
    -DCMAKE_PREFIX_PATH="$base/sysroot/usr" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" \
    -DCMAKE_BUILD_RPATH="$base/sysroot/usr/lib/x86_64-linux-gnu" \
    -DCMAKE_EXE_LINKER_FLAGS="-Wl,--disable-new-dtags"
cmake --build "$build" --target prizrak -j "${PRIZRAK_PROCESSI:-8}"
exec python3 tools/tablet/avvia.py --gioco "$build/prizrak" "$@"
