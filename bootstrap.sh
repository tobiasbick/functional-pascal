#!/bin/sh
# [Documentation](docs/pascal/program-structure/build/bootstrap.md#verification-entry-points)
set -eu
if [ "$#" -gt 0 ]; then
    echo 'Usage: ./bootstrap.sh [--help]'
    [ "$#" -eq 1 ] && [ "$1" = --help ] || exit 2
    echo 'Build and publish the SDK. Then run fpas sdk build.'
    exit 0
fi
cd "$(dirname "$0")"
[ "$(uname -sm)" = "Linux x86_64" ] || { echo 'FPAS requires x86-64 Linux.' >&2; exit 1; }
[ ! -L .bootstrap ] || { echo 'Refusing redirected .bootstrap directory.' >&2; exit 1; }
mkdir -p .bootstrap
seed=$(mktemp -d .bootstrap/seed-XXXXXXXX)
trap 'rm -rf -- "$seed"' EXIT
export CC="${CC:-cc}"
(
    cd "$seed"
    printf '%s\n' ../../src/snapshot/linux/bootstrap.c ../../src/snapshot/linux/part*.c |
        xargs -P "$(nproc)" -n 1 "$CC" -std=c11 -O1 -Wall -fno-builtin -DFPAS_SPLIT -I../../src/snapshot/support -pthread -c
    "$CC" -o stage1 ./*.o -pthread -ldl -lm -l:libssl.so.3 -l:libcrypto.so.3
)
unset FPAS_STD_ROOT FPAS_RUNTIME_ROOT FPAS_CACHE_DIR FPAS_OUTPUT
"$seed/stage1" --std-root src/fpas/std --progress off sdk bootstrap "$seed"
