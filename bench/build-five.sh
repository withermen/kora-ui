#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
make build/note
g++ -O2 -fPIC bench/qt.cpp $(pkg-config --cflags --libs Qt5Widgets) -o build/qt
(cd bench/tauri && cargo build --release --locked)
cp "${CARGO_TARGET_DIR:-bench/tauri/target}/release/kora-tauri-bench" build/tauri
sh bench/flutter/build.sh
