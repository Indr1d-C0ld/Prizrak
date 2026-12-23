#!/usr/bin/env bash
# Disegna ogni schermata con un motore già compilato.
#   disegna.sh <radice> <build> <uscita> [filtro]
# <radice>: la cartella con engine/ e data/; <uscita>: una cartella nuova; <filtro>: solo i lavori che lo contengono (espressione regolare).
# In ambiente: NASTRI (i nastri di riferimento), PARI (quanti lavori insieme, 12), OPZIONI (opzioni in più per il compilatore).
set -euo pipefail
qui=$(cd "$(dirname "$0")" && pwd)
radice=$(realpath "$1") build=$(realpath "$2") uscita=$3 filtro=${4:-.}
nastri=$(realpath "${NASTRI:-$qui/../../prova_a_mano/nastri_riferimento}")
mkdir -p "$uscita"
uscita=$(realpath "$uscita")
temporanea=$(mktemp -d)   # la cartella di lavoro di ogni lavoro; resta in $TMPDIR se qualcosa va storto
e=$radice/engine
sdl=$(dirname "$(sed -n 's/^SDL3_DIR:PATH=//p' "$build/CMakeCache.txt")")   # lib/cmake/SDL3: la libreria sta due cartelle più su; servono i nomi dei tasti
sdl=$(dirname "$sdl")
# shellcheck disable=SC2086
"${CXX:-c++}" -O1 -std=c++20 -ffp-contract=off -I"$e/app" -I"$e/grafica/include" -I"$e/nucleo/include" -I"$e/terzi/tomlplusplus" \
    "$qui/schermate.cpp" -L"$build" -lpiattaforma -lscene -lgrafica -lnucleo -lpthread -L"$sdl" -lSDL3 -Wl,--disable-new-dtags,-rpath,"$sdl" ${OPZIONI:-} -o "$temporanea/schermate"
export temporanea radice nastri uscita
uno() {
    mkdir "$temporanea/$1"
    cd "$temporanea/$1"
    "$temporanea/schermate" "$radice/data" "$nastri" "$uscita" "$1" || { echo "ERRORE: $1" >&2; return 1; }
}
export -f uno
"$temporanea/schermate" elenco "$radice/data" | grep -E -- "$filtro" | xargs -P "${PARI:-12}" -I{} bash -c 'uno "$1"' _ {}
