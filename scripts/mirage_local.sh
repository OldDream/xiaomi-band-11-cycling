#!/bin/sh
set -eu

work=$(CDPATH='' cd -- "$(dirname -- "$0")/../work" && pwd -P)
case ${1:-} in
    first-frame|pause-reminder) library="$work/$1/library" ;;
    review-0.1.4) library="$work/migrated/review-v014/final/virtual/library" ;;
    *)
        printf '%s\n' 'Usage: sh scripts/mirage_local.sh {first-frame|pause-reminder|review-0.1.4} MIRAGE_COMMAND [ARGUMENTS...]' >&2
        exit 2
        ;;
esac
scratch="$work/run/$1"
shift

tools="$work/migrated/early/work"
cli="$tools/swift-build/out/Products/Debug/miragectl"
qemu="$tools/qemu-build/qemu-system-arm"
if [ ! -x "$cli" ] || [ ! -x "$qemu" ] || [ ! -d "$library" ]; then
    printf '%s\n' 'The local Mirage binaries and device library are required under work/.' >&2
    exit 1
fi

mkdir -p "$scratch"
MIRAGE_LIBRARY="$library" MIRAGE_QEMU="$qemu" TMPDIR="$scratch/" exec "$cli" "$@"
