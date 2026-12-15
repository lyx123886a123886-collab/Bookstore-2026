#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
src=src/main.cpp
input=debug/main.in
expected=debug/main.out
case "${1:-Bookstore}" in
  Parser) src=debug/parser_test.cpp; input=debug/parser.in; expected='' ;;
  Bookstore) ;;
  Basic-1) input=../testcases/testcases/BasicTestCase-1/1.in; expected="${input%.in}.out" ;;
  *) exit 2 ;;
esac
[[ -f "$src" ]] || { echo "Missing $src"; exit 1; }
mkdir -p debug/run
work=$(mktemp -d debug/run/test.XXXXXX)
echo "Results: $work"
g++ -std=c++17 -g -O1 -Wall -Wextra -D_GLIBCXX_ASSERTIONS -Isrc -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer "$src" -o "$work/code"
sed 's/\r$//' "$input" > "$work/input"
(cd "$work" && ./code < input > actual)
if [[ -z "$expected" ]]; then
  cat "$work/actual"
else
  sed 's/\r$//' "$expected" > "$work/expected"
  diff -u --strip-trailing-cr "$work/expected" "$work/actual"
  echo PASS
fi
