#!/bin/sh
set -eu

runner=$1
output=$2
version=$(awk '$2 == "CLIB3_LIBRARY_VERSION" {print $3}' "$(dirname "$0")/version.h")
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
mkdir "$scratch/volumes" "$scratch/empty"
cp "$output/smoke" "$scratch/smoke"

run()
{
    "$runner" --vols-base-dir "$scratch/volumes" -C 68000 \
        -V "clib3libs:$1" -a libs:clib3libs: "$scratch/smoke" smoke
}

run "$output" > "$scratch/installed.log" 2>&1 || { cat "$scratch/installed.log"; exit 1; }
for line in "inner context OK" "outer context OK" "outer destructor OK"; do
    if ! grep -Fxq "$line" "$scratch/installed.log"; then
        cat "$scratch/installed.log"
        exit 1
    fi
done

status=0
run "$scratch/empty" > "$scratch/missing.log" 2>&1 || status=$?
if [ "$status" -ne 20 ] ||
    ! grep -Fxq "Cannot open clib3.library (version $version or newer required)." "$scratch/missing.log"; then
    cat "$scratch/missing.log"
    exit 1
fi

if [ -n "${MISMATCH_LIBDIR:-}" ]; then
    status=0
    run "$MISMATCH_LIBDIR" > "$scratch/incompatible.log" 2>&1 || status=$?
    if [ "$status" -ne 20 ] ||
        ! grep -Fxq 'Cannot start with the installed clib3.library.' "$scratch/incompatible.log"; then
        cat "$scratch/incompatible.log"
        exit 1
    fi
fi

printf '%s\n' "clib3.library smoke tests passed"
