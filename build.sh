#!/bin/sh
# [Documentation](docs/pascal/program-structure/build/bootstrap.md)
set -eu
cd "$(dirname "$0")"
exec cmake -P cmake/build.cmake -- "$@"
