@echo off
rem [Documentation](docs/pascal/program-structure/build/bootstrap.md)
setlocal
pushd "%~dp0" || exit /b 1
call :verify %*
set "verifyCode=%errorlevel%"
popd
exit /b %verifyCode%

:verify
cmake -P cmake/verify.cmake -- %*
if errorlevel 1 exit /b %errorlevel%
if "%~1"=="--help" exit /b 0
if "%~2"=="--help" exit /b 0
if "%~1"=="dev" exit /b 0
echo Checking fpas.workspace with fpas check
bin\fpas.exe check fpas.workspace
if errorlevel 1 exit /b %errorlevel%
if "%~1"=="quick" exit /b 0
set "FPAS_TEST_BOOTSTRAP=%CD%\.bootstrap\verify\windows\runtime\Release\fpas-bootstrap.exe"
set "FPAS_TEST_FOREIGN_FIXTURE=%CD%\.bootstrap\verify\windows\runtime\Release\fpas-native-fixture.dll"
set "jobs=4"
if defined NUMBER_OF_PROCESSORS (
    if %NUMBER_OF_PROCESSORS% GEQ 16 (
        set "jobs=8"
    ) else (
        if %NUMBER_OF_PROCESSORS% GEQ 8 set "jobs=6"
    )
)
echo Running fpas test on fpas.workspace with %jobs% jobs
bin\fpas.exe test --jobs %jobs% --timeout-ms 60000 fpas.workspace
exit /b %errorlevel%
