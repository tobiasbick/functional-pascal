# [Documentation](docs/pascal/program-structure/build/distribution.md)

$ErrorActionPreference = 'Stop'
& cmake -P (Join-Path $PSScriptRoot 'cmake/dist.cmake')
exit $LASTEXITCODE
