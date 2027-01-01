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
case "$(uname -sm)" in
    "Linux x86_64")
        snapshot=src/snapshot/linux
        cpus=$(nproc)
        libs='-pthread -ldl -lm -l:libssl.so.3 -l:libcrypto.so.3'
        ;;
    "FreeBSD amd64")
        snapshot=src/snapshot/freebsd
        cpus=$(sysctl -n hw.ncpu)
        libs='-pthread -lm -lssl -lcrypto'
        ;;
    *)
        echo 'FPAS requires x86-64 Linux or amd64 FreeBSD.' >&2
        exit 1
        ;;
esac
[ ! -L .bootstrap ] || { echo 'Refusing redirected .bootstrap directory.' >&2; exit 1; }
mkdir -p .bootstrap
seed=$(mktemp -d .bootstrap/seed-XXXXXXXX)
trap 'rm -rf -- "$seed"' EXIT
export CC="${CC:-cc}"
(
    cd "$seed"
    printf '%s\n' "../../$snapshot/bootstrap.c" "../../$snapshot/part"*.c |
        xargs -P "$cpus" -n 1 "$CC" -std=c11 -O1 -Wall -fno-builtin -DFPAS_SPLIT -I../../src/snapshot/support -pthread -c
    "$CC" -o stage1 ./*.o $libs
)
unset FPAS_STD_ROOT FPAS_RUNTIME_ROOT FPAS_CACHE_DIR FPAS_OUTPUT
"$seed/stage1" --std-root src/fpas/std --progress off sdk bootstrap "$seed"
