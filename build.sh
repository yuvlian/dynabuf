#!/bin/bash
set -e
OPT_FLAGS="-O3"
OUT="dynac"
if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" || "$OSTYPE" == "cygwin" ]]; then
    OUT="dynac.exe"
fi

echo "building dynac..."
gcc src/compiler/main.c -o $OUT -I src/compiler $OPT_FLAGS
echo "build success"
