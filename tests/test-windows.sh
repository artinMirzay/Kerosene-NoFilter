#!/usr/bin/env bash
# Run after build.sh. The fake ViceHook only ever lives in a temporary directory.
set -eu
cd "$(dirname "$0")/.."
prefix=${CROSS:-x86_64-w64-mingw32-}
cxx=${CXX:-${prefix}g++}
wine=${WINE:-wine}
dir=$(mktemp -d "$PWD/build/test-XXXXXXXX")
trap 'rm -rf -- "$dir"' EXIT
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -Isrc -DNOMINMAX -static)
"$cxx" "${flags[@]}" -Ithird_party/minhook/include tests/render.cpp build/{buffer,hook,trampoline,hde64}.o -o "$dir/render.exe"
"$cxx" "${flags[@]}" -shared tests/vicehook_stub.cpp -Wl,--out-implib,"$dir/host.lib" -o "$dir/ViceHook.dll"
"$cxx" "${flags[@]}" -Wno-cast-function-type -Ithird_party/kerosene tests/host.cpp "$dir/host.lib" -o "$dir/host.exe"
cp build/NoFilter.asi build/NoFilterTimecycle.dll "$dir/"
cd "$dir"
"$wine" render.exe
for fixture in menu wrong duplicate missing valid; do "$wine" host.exe "$fixture"; done
