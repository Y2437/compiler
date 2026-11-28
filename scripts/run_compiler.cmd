@echo off
setlocal EnableExtensions

rem Build the compiler, generate every stage's output, and compare MARS output.
rem Requirements: CMake, MinGW Makefiles, Java 17 or newer, and the course MARS JAR.

pushd "%~dp0.."
set "SCRIPT_DIR=%CD%"
popd
set "BUILD_DIR=%SCRIPT_DIR%\build-win"
set "OUT_DIR=%SCRIPT_DIR%\output"
set "EXE=%BUILD_DIR%\Compiler.exe"
set "MARS_JAR=%SCRIPT_DIR%\mars\mars-2026-BUAA.jar"
set "INPUT_DIR=%SCRIPT_DIR%\sysy_test\input"
set "EXPECT_DIR=%SCRIPT_DIR%\sysy_test\output"

where cmake >nul 2>nul
if errorlevel 1 (
    echo cmake was not found in PATH.
    exit /b 1
)
where java >nul 2>nul
if errorlevel 1 (
    echo java was not found in PATH. MARS requires Java 17 or newer.
    exit /b 1
)
if not exist "%MARS_JAR%" (
    echo MARS JAR was not found at %MARS_JAR%
    exit /b 1
)
for /f "delims=" %%J in ('where java') do (
    set "JAVA=%%J"
    goto java_found
)
:java_found

echo ===== Building Compiler =====
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
cmake -S "%SCRIPT_DIR%" -B "%BUILD_DIR%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DONLINE_JUDGE=OFF
if errorlevel 1 exit /b 1
cmake --build "%BUILD_DIR%"
if errorlevel 1 exit /b 1
echo ===== Build completed =====

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"
set /a pass=0
set /a fail=0
set /a skip=0

for %%F in ("%SCRIPT_DIR%\sysy_test\src\testfile*.c") do call :test_file "%%~fF"

echo ==============================
echo Passed: %pass%. Failed: %fail%. Skipped: %skip%.
echo Results are stored in %OUT_DIR%
if %fail% gtr 0 exit /b 1
exit /b 0

:test_file
set "name=%~n1"
set "id=%name:testfile=%"
set "prefix=%OUT_DIR%\%name%_"
set "input=%INPUT_DIR%\input%id%.txt"
set "expect=%EXPECT_DIR%\output%id%.txt"
set "mips=%prefix%mips.txt"
set "actual=%prefix%actual.txt"
set "marsErr=%prefix%mars_error.txt"
set "errorOut=%prefix%error.txt"

echo ===== Testing %name% =====
pushd "%SCRIPT_DIR%"
"%EXE%" "%prefix%" < "%~f1" >nul 2>nul
set "compileExit=%ERRORLEVEL%"
popd

if not "%compileExit%"=="0" goto compile_fail
if not exist "%mips%" goto compile_fail
if exist "%errorOut%" for %%A in ("%errorOut%") do if %%~zA gtr 0 goto semantic_fail
if not exist "%input%" goto missing_files
if not exist "%expect%" goto missing_files

pushd "%OUT_DIR%"
java -jar "%MARS_JAR%" --no-copyright --max-steps 10000000 "%mips%" < "%input%" > "%actual%" 2> "%marsErr%"
set "marsExit=%ERRORLEVEL%"
popd
if not "%marsExit%"=="0" goto mars_fail

set "actualNorm=%TEMP%\mips_actual_%id%.txt"
set "expectedNorm=%TEMP%\mips_expected_%id%.txt"
call :normalize "%actual%" "%actualNorm%"
call :normalize "%expect%" "%expectedNorm%"
fc /L "%actualNorm%" "%expectedNorm%" >nul
set "compareExit=%ERRORLEVEL%"
del /q "%actualNorm%" "%expectedNorm%" >nul 2>nul
if not "%compareExit%"=="0" goto output_mismatch
echo [PASS] %name%
set /a pass+=1
exit /b 0

:compile_fail
echo [FAIL] %name%: compiler exited with code %compileExit%
set /a fail+=1
exit /b 0

:semantic_fail
echo [FAIL] %name%: errors were reported
type "%errorOut%"
set /a fail+=1
exit /b 0

:missing_files
echo [SKIP] %name%: missing input or expected output
set /a skip+=1
exit /b 0

:mars_fail
echo [FAIL] %name%: MARS exited with code %marsExit%
if exist "%marsErr%" type "%marsErr%"
set /a fail+=1
exit /b 0

:output_mismatch
echo [FAIL] %name%: output mismatch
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
