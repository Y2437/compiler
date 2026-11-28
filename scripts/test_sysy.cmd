@echo off
setlocal EnableExtensions

rem Build the reference programs and compare their output with the expected files.

pushd "%~dp0.."
set "SCRIPT_DIR=%CD%"
popd
set "TEST_DIR=%SCRIPT_DIR%\sysy_test"
set "SRC_DIR=%TEST_DIR%\src"
set "INC_DIR=%TEST_DIR%\include"
set "OUT_DIR=%TEST_DIR%\out"
set "INPUT_DIR=%TEST_DIR%\input"
set "EXPECT_DIR=%TEST_DIR%\output"

where gcc >nul 2>nul
if errorlevel 1 (
    echo gcc was not found in PATH.
    exit /b 1
)
if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"
set /a buildError=0
for %%F in ("%SRC_DIR%\testfile*.c") do call :build_reference "%%~fF"
if %buildError% gtr 0 exit /b 1

set /a pass=0
set /a fail=0
set /a skip=0
for %%F in ("%INPUT_DIR%\input*.txt") do call :test_reference "%%~fF"

echo ==============================
echo Passed: %pass%. Failed: %fail%. Skipped: %skip%.
if %fail% gtr 0 exit /b 1
exit /b 0

:build_reference
set "name=%~n1"
echo ===== Building %name%.exe =====
gcc -O2 -Wall -I"%INC_DIR%" -include "%INC_DIR%\libsysy.h" -x c "%~f1" -x none "%INC_DIR%\libsysy.c" -o "%OUT_DIR%\%name%.exe"
if errorlevel 1 set /a buildError+=1
exit /b 0

:test_reference
set "name=%~n1"
set "id=%name:input=%"
set "exe=%OUT_DIR%\testfile%id%.exe"
set "expect=%EXPECT_DIR%\output%id%.txt"
set "actual=%TEMP%\sysy_actual_%id%.txt"

if not exist "%exe%" goto missing_reference
if not exist "%expect%" goto missing_reference
"%exe%" < "%~f1" > "%actual%" 2>nul
if errorlevel 1 goto reference_fail
set "actualNorm=%TEMP%\sysy_actual_normalized_%id%.txt"
set "expectedNorm=%TEMP%\sysy_expected_normalized_%id%.txt"
call :normalize "%actual%" "%actualNorm%"
call :normalize "%expect%" "%expectedNorm%"
fc /L "%actualNorm%" "%expectedNorm%" >nul
set "compareExit=%ERRORLEVEL%"
del /q "%actual%" "%actualNorm%" "%expectedNorm%" >nul 2>nul
if not "%compareExit%"=="0" goto reference_mismatch
echo [PASS] testfile%id%
set /a pass+=1
exit /b 0

:missing_reference
echo [SKIP] %name%: missing executable or expected output
set /a skip+=1
exit /b 0

:reference_fail
echo [FAIL] testfile%id%: reference program exited with an error
set /a fail+=1
exit /b 0

:reference_mismatch
echo [FAIL] testfile%id%
echo Expected: %expect%
echo Actual:   %actual%
set /a fail+=1
exit /b 0

:normalize
set "lastLine=0"
for /f "tokens=1 delims=:" %%N in ('findstr /n ".+" "%~1"') do set "lastLine=%%N"
if "%lastLine%"=="0" (
    type nul > "%~2"
    exit /b 0
)
(for /f "tokens=1* delims=:" %%A in ('findstr /n ".*" "%~1"') do if %%A leq %lastLine% echo %%A:%%B) > "%~2"
exit /b 0
