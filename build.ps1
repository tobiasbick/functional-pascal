# [Documentation](docs/pascal/program-structure/build/bootstrap.md)
$ErrorActionPreference = 'Stop'
& cmake -P (Join-Path $PSScriptRoot 'cmake/build.cmake') -- @args
exit $LASTEXITCODE
