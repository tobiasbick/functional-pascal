# [Documentation](docs/pascal/program-structure/build/bootstrap.md)
$ErrorActionPreference = 'Stop'
$tree = Join-Path $PSScriptRoot '.bootstrap/build/windows'
$compiler = Join-Path $tree 'host/fpas.exe'
if (!(Test-Path -LiteralPath $compiler -PathType Leaf) -or
    !(Test-Path -LiteralPath (Join-Path $tree 'host/ready') -PathType Leaf)) {
    [Console]::Error.WriteLine('No compatible FPAS host. Run .\bootstrap.ps1 first.')
    exit 1
}
Push-Location -LiteralPath $PSScriptRoot
try {
    if ($args.Count -eq 0) {
        & $compiler sdk build
    } else {
        & $compiler sdk @args
    }
    $code = $LASTEXITCODE
} finally {
    Pop-Location
}
exit $code
