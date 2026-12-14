#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
classi="$PWD/app/build/intermediates/built_in_kotlinc/debug/compileDebugKotlin/classes"
stdlib=$(find "${GRADLE_USER_HOME:-$HOME/.gradle}/caches/modules-2/files-2.1/org.jetbrains.kotlin/kotlin-stdlib/2.3.20" -name 'kotlin-stdlib-2.3.20.jar' -print -quit)
temp=$(mktemp -d)
trap 'rm -f "$temp"/{key.pem,crt.pem,Prova.class}; rmdir "$temp"' EXIT
cp="$temp:$classi:$stdlib"
javac -cp "$cp" -d "$temp" prove/Prova.java
script="$PWD/prove/prova.py"
cd "$temp"
openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:prime256v1 -keyout key.pem -out crt.pem -nodes -days 1 -subj /CN=prova
python3 "$script" "$cp"
