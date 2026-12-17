#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined,address -no-pie -Isrc tests/logic.cpp -o build/logic
build/logic
