#!/bin/sh
set -eu

runner=$1
case "$runner" in
    */*) runner=$(realpath "$runner") ;;
esac
output=$2
version=$(awk '$2 == "CLIB3_LIBRARY_VERSION" {print $3}' "$(dirname "$0")/version.h")
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
mkdir "$scratch/volumes" "$scratch/empty"
cp "$3" "$scratch/smoke"
cp "$4" "$scratch/CLib3Test"

run()
{
    libdir=$1
    shift
    (
        cd "$scratch"
        "$runner" --vols-base-dir "$scratch/volumes" -C 68000 -m 8192 \
            -V "clib3libs:$libdir" -a libs:clib3libs: "$@"
    )
}

run "$output" "$scratch/smoke" smoke > "$scratch/installed.log" 2>&1 || { cat "$scratch/installed.log"; exit 1; }
for line in "inner context OK" "outer context OK" "outer destructor OK"; do
    if ! grep -Fxq "$line" "$scratch/installed.log"; then
        cat "$scratch/installed.log"
        exit 1
    fi
done

status=0
run "$scratch/empty" "$scratch/smoke" smoke > "$scratch/missing.log" 2>&1 || status=$?
if [ "$status" -ne 20 ] ||
    ! grep -Fxq "Cannot open clib3.library ( v$version.0+ )." "$scratch/missing.log"; then
    cat "$scratch/missing.log"
    exit 1
fi

if [ -n "${MISMATCH_LIBDIR:-}" ]; then
    status=0
    run "$(realpath "$MISMATCH_LIBDIR")" "$scratch/smoke" smoke > "$scratch/incompatible.log" 2>&1 || status=$?
    if [ "$status" -ne 20 ] ||
        ! grep -Fxq 'Cannot start with the installed clib3.library.' "$scratch/incompatible.log"; then
        cat "$scratch/incompatible.log"
        exit 1
    fi
fi

printf '%s\n' "clib3.library smoke tests passed"

check_libc()
{
    expected_status=$1
    mode=$2
    shift
    shift
    status=0
    run "$output" "$scratch/CLib3Test" "$mode" > "$scratch/libc.log" 2>&1 || status=$?
    if [ "$status" -ne "$expected_status" ]; then
        cat "$scratch/libc.log"
        printf 'CLib3Test %s expected return code %s, got %s\n' "$mode" "$expected_status" "$status" >&2
        return 1
    fi
    if grep -Fq 'FAIL ' "$scratch/libc.log"; then
        cat "$scratch/libc.log"
        return 1
    fi
    for line do
        if ! grep -Fxq "$line" "$scratch/libc.log"; then
            cat "$scratch/libc.log"
            return 1
        fi
    done
}

result=0
check_libc 0 string "string.h OK" "atexit LIFO and destructor OK" || result=1
check_libc 0 stdio "stdio.h OK" "atexit LIFO and destructor OK" || result=1
check_libc 0 stdlib "stdlib.h OK" "atexit LIFO and destructor OK" || result=1
check_libc 0 slab "slab allocator OK" || result=1
check_libc 5 exit 'Calling exit' "atexit LIFO and destructor OK" || result=1
check_libc 6 _exit 'Calling _exit' || result=1
check_libc 7 _Exit 'Calling _Exit' || result=1
check_libc 20 abort 'Calling abort' || result=1
[ "$result" -eq 0 ] || exit "$result"
printf '%s\n' "clib3 libc regression tests passed"
