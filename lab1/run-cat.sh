#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p results
{
    date -u '+UTC: %Y-%m-%d %H:%M:%S'
    uname -a
    cat --version | head -n 1
    strace -V | head -n 1
    printf 'LANG=%s\n' "${LANG-}"
} > results/environment.txt
strace -o results/one.trace cat inputs/one.txt > results/one.out
strace -o results/multiple.trace cat inputs/one.txt inputs/two.txt > results/multiple.out
strace -o results/stdin.trace cat < inputs/stdin.txt > results/stdin.out
strace -o results/redirect.trace cat inputs/two.txt > results/redirect.out
set +e
strace -o results/missing.trace cat inputs/does-not-exist.txt > results/missing.out 2> results/missing.err
status=$?
set -e
printf '%s\n' "$status" > results/missing.status
[ "$status" -ne 0 ] || { echo 'Expected missing file to fail' >&2; exit 1; }
cmp inputs/one.txt results/one.out
cat inputs/one.txt inputs/two.txt | cmp - results/multiple.out
cmp inputs/stdin.txt results/stdin.out
cmp inputs/two.txt results/redirect.out
