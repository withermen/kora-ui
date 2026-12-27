#!/bin/sh
set -eu
cd "$(dirname "$0")"
sdk=$(dirname "$(dirname "$(readlink -f "$(command -v flutter)")")")
engine=$sdk/bin/cache/artifacts/engine/linux-x64-release
out=../../build/flutter
mkdir -p "$out/data" "$out/lib"
if [ "${OFFLINE_CONFIG:-0}" = 1 ]; then
    test -f .dart_tool/package_config.json
else
    flutter pub get
fi
# This workload has no assets, plugins or platform channels beyond the engine.
tmp=../../build/fluttertmp
mkdir -p "$tmp/flutter_assets"
e=$sdk/bin/cache/artifacts/engine
"$sdk/bin/cache/dart-sdk/bin/dartaotruntime" "$e/linux-x64/frontend_server_aot.dart.snapshot" \
    --sdk-root "$e/common/flutter_patched_sdk_product/" --target=flutter --aot --tfa \
    -Ddart.vm.product=true --packages .dart_tool/package_config.json --output-dill "$tmp/app.dill" lib/main.dart
"$engine/gen_snapshot" --snapshot_kind=app-aot-elf --elf="$tmp/libapp.so" --strip "$tmp/app.dill"
cp -r ../../build/fluttertmp/flutter_assets "$out/data/"
cp "$sdk/bin/cache/artifacts/engine/linux-x64/icudtl.dat" "$out/data/"
cp ../../build/fluttertmp/libapp.so "$engine/libflutter_linux_gtk.so" "$out/lib/"
g++ -O2 runner.cc -I"$engine" -L"$engine" -lflutter_linux_gtk -Wl,-rpath,'$ORIGIN/lib' $(pkg-config --cflags --libs gtk+-3.0) -o "$out/app"
