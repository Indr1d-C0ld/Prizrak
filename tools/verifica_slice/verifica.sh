#!/usr/bin/env bash
# Eseguire dopo aver compilato il motore. Gli attesi fotografano il menu del 12/12/2026, con «Cavalleria a terra» (ordine 22, guerra limitata e convenzionale) dal 14/12/2026.
set -euo pipefail
cd "$(dirname "$0")/../.."
radice=$PWD
build=${1:-engine/build}
temporanea=$(mktemp -d)
trap 'rm -rf -- "$temporanea"' EXIT
"${CXX:-c++}" -O2 -std=c++20 -ffp-contract=off -Iengine/app -Iengine/grafica/include \
    -Iengine/nucleo/include -Iengine/terzi/tomlplusplus tools/verifica_slice/catalogo.cpp \
    -L"$build" -lscene -lgrafica -lnucleo -lpthread -o "$temporanea/catalogo"
for gruppo in 0 1 2 3 4; do
    mkdir "$temporanea/$gruppo"
    (cd "$temporanea/$gruppo" && ../catalogo "$radice/data" "$gruppo") | tee -a "$temporanea/esiti.tsv"
done
diff -u tools/verifica_slice/attesi.tsv "$temporanea/esiti.tsv"
