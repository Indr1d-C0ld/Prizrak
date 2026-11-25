#!/bin/bash
# Configura, compila e prova il motore senza nulla di installato nel sistema (niente sudo):
# CMake e Ninja in tools/deps, SDL3 3.2.10 dai pacchetti Debian estratti in tools/deps/sysroot (come melchior-688).
#   engine/costruisci.sh                compila e lancia le prove a fette, in più processi (engine/prove_a_fette.sh, dalla 0.88.1)
#   engine/costruisci.sh --pulito       ricomincia da una cartella di build vuota
#   engine/costruisci.sh --ctest        le prove come prima della 0.88.1: un processo solo, con ctest (più di un'ora)
# Le due opzioni vanno anche insieme. PROVE_PROCESSI e PROVE_FETTA regolano le fette (vedi prove_a_fette.sh)
set -euo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
DEPS="$RADICE/tools/deps"
SYSROOT="$DEPS/sysroot/usr"
LIBDIR="$SYSROOT/lib/x86_64-linux-gnu"
BUILD="$RADICE/engine/build"
export PATH="$DEPS/cmake/bin:$DEPS/ninja:$PATH"

pulito=0
ctest_solo=0
for a in "$@"; do
  case "$a" in
    --pulito) pulito=1 ;;
    --ctest) ctest_solo=1 ;;
    *) echo "costruisci.sh: opzione sconosciuta $a (--pulito, --ctest)" >&2; exit 2 ;;
  esac
done

if [[ "$pulito" -eq 1 ]]; then rm -rf "$BUILD"; fi
if [[ ! -f "$LIBDIR/libSDL3.so" ]]; then
  echo "SDL3 mancante: vedi engine/README.md (apt-get download + dpkg -x in tools/deps)" >&2; exit 1
fi
cmake -S "$RADICE/engine" -B "$BUILD" -G Ninja -DCMAKE_MAKE_PROGRAM="$DEPS/ninja/ninja" \
  -DCMAKE_PREFIX_PATH="$SYSROOT" \
  -DCMAKE_BUILD_RPATH="$LIBDIR" \
  -DCMAKE_EXE_LINKER_FLAGS="-Wl,--disable-new-dtags" >/dev/null   # RPATH (non RUNPATH): vale anche per libsndio
cmake --build "$BUILD"
if [[ "$ctest_solo" -eq 1 ]]; then
  ctest --test-dir "$BUILD" --output-on-failure
else
  "$RADICE/engine/prove_a_fette.sh" "$BUILD/prove"
fi
