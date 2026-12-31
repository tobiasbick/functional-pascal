# [Documentation](../../docs/pascal/program-structure/build/build-source.md#build-driver)
# Use the tools from an x64 developer prompt or load them for this invocation.
$ErrorActionPreference = 'Stop'
if ($env:VSCMD_ARG_TGT_ARCH -ne 'x64' -or !(Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    $finder = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    $vs = & $finder -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'Install the Visual Studio x64 C++ build tools.' }
    Push-Location -LiteralPath (Join-Path $vs 'Common7\Tools')
    try {
        $settings = & $env:ComSpec /d /c '.\VsDevCmd.bat -no_logo -arch=x64 -host_arch=x64 >nul && set'
        if ($LASTEXITCODE) { throw 'Cannot load the MSVC x64 build environment.' }
    } finally {
        Pop-Location
    }
    foreach ($line in $settings) {
        if ($line -match '^([^=]+)=(.*)$') { [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2]) }
    }
}
& cl.exe @args
exit $LASTEXITCODE
