#!/bin/bash
set -e

cleanup() {
    echo -e "\npress enter to exit..."
    read
}
trap cleanup EXIT

./build.sh

DYNAC="./dynac"
if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" || "$OSTYPE" == "cygwin" ]]; then
    DYNAC="./dynac.exe"
fi

echo -e "\nrunning dynac with test/example.proto..."
$DYNAC test/example.proto --name example --build

echo -e "\nrunning rust tests..."
cp example.rs test/rust/src/bindings.rs

cd test/rust
cargo run
cd ../..

echo -e "\ndone."
