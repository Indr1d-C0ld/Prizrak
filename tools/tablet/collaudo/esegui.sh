#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../../.."
temp=$(mktemp -d)
trap 'rm -rf -- "$temp"' EXIT
base=tools/tablet/collaudo
classi="$PWD/android/PrizrakTablet/app/build/intermediates/built_in_kotlinc/debug/compileDebugKotlin/classes"
stdlib=$(find "${GRADLE_USER_HOME:-$HOME/.gradle}/caches/modules-2/files-2.1/org.jetbrains.kotlin/kotlin-stdlib/2.3.20" -name 'kotlin-stdlib-2.3.20.jar' -print -quit)
cp="$temp:$classi:$stdlib"
javac -cp "$cp" -d "$temp" "$base/Pannelli.java"
"${CXX:-c++}" -O2 -std=c++20 -ffp-contract=off -Iengine/app -Iengine/grafica/include \
    -Iengine/nucleo/include -Iengine/terzi/tomlplusplus "$base/volo.cpp" \
    -L"${1:-engine/build}" -lscene -lgrafica -lnucleo -lpthread -o "$temp/volo"
python3 -B "$base/collega.py" "$temp" "$cp"
