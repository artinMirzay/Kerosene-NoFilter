#!/usr/bin/env bash
# Cross-build both x64 Windows files with MinGW-w64.
set -eu
cd "$(dirname "$0")"
prefix=${CROSS:-x86_64-w64-mingw32-}
cc=${CC:-${prefix}gcc}
cxx=${CXX:-${prefix}g++}
mkdir -p build
cd build
mh=../third_party/minhook
"${prefix}dlltool" -d ../third_party/vicehook/ViceHook.def -l ViceHook.lib
"$cc" -c -O2 "$mh"/src/{buffer,hook,trampoline}.c "$mh"/src/hde/hde64.c
flags=(-std=c++17 -Wall -Wextra -Wpedantic -O2 -DNOMINMAX -static -s -shared -Wl,--no-insert-timestamp)
"$cxx" "${flags[@]}" -I"$mh/include" ../src/timecycle.cpp buffer.o hook.o trampoline.o hde64.o \
    -Wl,--out-implib,NoFilterTimecycle.lib -o NoFilterTimecycle.dll
"$cxx" "${flags[@]}" -I../third_party/kerosene ../src/addon.cpp NoFilterTimecycle.lib ViceHook.lib -o NoFilter.asi
echo "Built build/NoFilter.asi and build/NoFilterTimecycle.dll"
