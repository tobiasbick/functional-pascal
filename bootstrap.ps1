# [Documentation](docs/pascal/program-structure/build/bootstrap.md#verification-entry-points)
$ErrorActionPreference = 'Stop'
& cmake -P (Join-Path $PSScriptRoot 'cmake/build.cmake') -- bootstrap @args
exit $LASTEXITCODE
