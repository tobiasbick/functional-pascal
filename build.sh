#!/bin/sh
# [Documentation](docs/pascal/program-structure/build/bootstrap.md)
set -eu
case "$0" in
    */*) CDPATH= cd -- "${0%/*}" ;;
esac
tree=.bootstrap/build/linux
if [ ! -x "$tree/host/fpas" ] || [ ! -f "$tree/host/ready" ]; then
    echo "No compatible FPAS host. Run ./bootstrap.sh first." >&2
    exit 1
fi
if [ "$#" -eq 0 ]; then
    set -- build
fi
exec "$tree/host/fpas" sdk "$@"
