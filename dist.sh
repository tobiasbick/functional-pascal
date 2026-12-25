#!/bin/sh
# [Documentation](docs/pascal/program-structure/build/distribution.md)

set -eu
CDPATH= cd -- "$(dirname -- "$0")"
exec cmake -P cmake/dist.cmake
