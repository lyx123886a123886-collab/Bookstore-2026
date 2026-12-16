#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
data="$root/../testcases/testcases"
target=${1:-all}
shopt -s nullglob
groups=()
for dir in "$data"/{Basic,Advanced,Complex,Robust}TestCase-*; do
    if [[ $target == all || ${dir##*/} == "$target" || ( $target =~ ^[0-9]+$ && -f "$dir/$target.in" ) ]]; then
        groups+=("$dir")
    fi
done
if (( ! ${#groups[@]} )); then echo "Unknown test: $target, check $data" >&2; exit 2; fi

if [[ ${FAST:-0} == 1 ]]; then
    # Keep database seeks and writes on the Linux filesystem under WSL.
    out=$(mktemp -d /tmp/bookstore-check.XXXXXX)
    flags=(-O2)
else
    mkdir -p "$root/debug/run"
    out=$(mktemp -d "$root/debug/run/check.XXXXXX")
    flags=(-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
echo "Results: $out"
g++ -std=c++17 "${flags[@]}" "$root/src/main.cpp" -o "$out/code"
passed=0
for dir in "${groups[@]}"; do
    echo "== ${dir##*/} =="
    db="$out/${dir##*/}"
    mkdir "$db"
    # In this dataset each group is one chain of consecutive dependencies.
    mapfile -t inputs < <(printf '%s\n' "$dir"/*.in | sort -V)
    for input in "${inputs[@]}"; do
        id=${input##*/}
        id=${id%.in}
        echo "Test $id"
        sed 's/\r$//' "$input" > "$out/input"
        sed 's/\r$//' "${input%.in}.out" > "$out/expected"
        if (cd "$db" && timeout 60s "$out/code" < "$out/input" > "$out/actual" 2> "$out/stderr"); then
            :
        else
            status=$?
            echo "Runtime failure $id (exit $status, 124 = timeout)"
            head -60 "$out/stderr"
            exit 1
        fi
        if ! diff -u --strip-trailing-cr --label expected --label actual "$out/expected" "$out/actual" > "$out/diff"; then
            echo "Output differs at test $id. Input: $input"
            head -35 "$out/diff" | cat -T
            exit 1
        fi
        ((++passed))
        if [[ $target == "$id" ]]; then break; fi
    done
done
echo "PASS: $passed tests"
