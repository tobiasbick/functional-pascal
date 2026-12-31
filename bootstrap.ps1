# [Documentation](docs/pascal/program-structure/build/bootstrap.md#verification-entry-points)
$ErrorActionPreference = 'Stop'
if ($args.Count) {
    Write-Output 'Usage: bootstrap.ps1 [--help]'
    if ($args.Count -ne 1 -or $args[0] -ne '--help') { exit 2 }
    Write-Output 'Build and publish the SDK. Then run fpas sdk build.'
    exit 0
}

$saved = @{}
Push-Location -LiteralPath $PSScriptRoot
try {
    if ($env:PROCESSOR_ARCHITECTURE -ne 'AMD64') { throw 'FPAS requires x64 Windows.' }
    $base = Join-Path $PSScriptRoot '.bootstrap'
    if (![IO.Directory]::Exists($base)) { New-Item -ItemType Directory -Path $base | Out-Null }
    if ((Get-Item -Force -LiteralPath $base).Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw 'Refusing redirected .bootstrap directory.'
    }
    $seed = '.bootstrap/seed-' + [Guid]::NewGuid().ToString('N')
    $work = (New-Item -ItemType Directory -Path $seed).FullName
    try {
        Push-Location -LiteralPath $work
        try {
            $parts = (Get-ChildItem ../../src/snapshot/windows/part*.c -File).FullName
            & powershell.exe -NoProfile -File ../../tools/bootstrap/msvc.ps1 /nologo /std:c11 /O2 /MT /W3 /bigobj /MP16 /DFPAS_SPLIT `
                /I../../src/snapshot/support /Fe:stage1.exe ../../src/snapshot/windows/bootstrap.c @parts `
                /link /Brepro /STACK:67108864 ws2_32.lib ntdll.lib shell32.lib bcrypt.lib secur32.lib crypt32.lib advapi32.lib
            if ($LASTEXITCODE) { exit $LASTEXITCODE }
        } finally {
            Pop-Location
        }
        foreach ($name in 'FPAS_STD_ROOT', 'FPAS_RUNTIME_ROOT', 'FPAS_CACHE_DIR', 'FPAS_OUTPUT') {
            $saved[$name] = [Environment]::GetEnvironmentVariable($name)
            [Environment]::SetEnvironmentVariable($name, $null)
        }
        & "$work/stage1.exe" --std-root src/fpas/std --progress off sdk bootstrap $seed
        $code = $LASTEXITCODE
    } finally {
        if ([IO.Path]::GetDirectoryName($work) -eq $base -and
            !((Get-Item -Force -LiteralPath $work).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            Remove-Item -LiteralPath $work -Recurse -Force
        }
    }
} finally {
    foreach ($name in $saved.Keys) { [Environment]::SetEnvironmentVariable($name, $saved[$name]) }
    Pop-Location
}
exit $code
