#!/bin/sh
set -eu
mkdir -p results/first-year
rm -f results/first-year/graph-saved.txt results/first-year/order-saved.txt 2>/dev/null || :
cc -std=c11 -Wall -Wextra -Werror -Ifirst-year/lab_2/include first-year/lab_2/src/*.c -o first-year/lab_2/app
cc -std=c11 -Wall -Wextra -Werror -Ifirst-year/lab_5/include first-year/lab_5/src/*.c -o first-year/lab_5/topsort_app
run_case() {
    name=$1; expected=$2; input=$3; shift 3
    set +e
    strace -f -o "results/first-year/$name.trace" "$@" < "$input" > "results/first-year/$name.out" 2> "results/first-year/$name.err"
    status=$?
    set -e
    printf '%s\n' "$status" > "results/first-year/$name.status"
    if [ "$status" -ne "$expected" ]; then
        printf '%s: expected status %s, got %s\n' "$name" "$expected" "$status" >&2
        exit 1
    fi
}
run_case table-search 0 inputs/table-search.txt ./first-year/lab_2/app first-year/lab_2/data/input.txt
run_case table-missing 1 /dev/null ./first-year/lab_2/app first-year/lab_2/data/missing.txt
run_case graph-ok 0 /dev/null ./first-year/lab_5/topsort_app first-year/lab_5/data/input.txt --output-graph results/first-year/graph-saved.txt --output-result results/first-year/order-saved.txt
run_case graph-cycle 1 /dev/null ./first-year/lab_5/topsort_app first-year/lab_5/data/cycle.txt
run_case graph-missing 2 /dev/null ./first-year/lab_5/topsort_app first-year/lab_5/data/missing.txt
grep -q '^7 Seven$' results/first-year/table-search.out
cmp first-year/lab_5/data/input.txt results/first-year/graph-saved.txt
printf '1 3 2 5 4 6\n' | cmp - results/first-year/order-saved.txt
for option in --output-graph --output-result; do
    status=0
    ./first-year/lab_5/topsort_app first-year/lab_5/data/input.txt "$option" /dev/full >/dev/null 2>&1 || status=$?
    if [ "$status" -ne 2 ]; then
        printf '%s /dev/full: expected status 2, got %s\n' "$option" "$status" >&2
        exit 1
    fi
done
