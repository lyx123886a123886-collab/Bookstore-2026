#!/bin/bash

set -e

cd "$(dirname "$0")"

work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

clang-tidy main.cpp -- -std=c++17
program="$work/main"
g++ -std=c++17 -g -O2 -Wall -Wextra -fno-omit-frame-pointer main.cpp -o "$program"
cd "$work"
"$program"