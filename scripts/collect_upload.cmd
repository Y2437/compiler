@echo off
setlocal EnableExtensions

rem Collect source files, test input, and expected output into sysy_test/upload.

pushd "%~dp0.."
set "SCRIPT_DIR=%CD%"
popd
set "TEST_DIR=%SCRIPT_DIR%\sysy_test"
set "UPLOAD_DIR=%TEST_DIR%\upload"

if exist "%UPLOAD_DIR%" rmdir /s /q "%UPLOAD_DIR%"
mkdir "%UPLOAD_DIR%"

for %%F in ("%TEST_DIR%\src\*.c") do (
    copy /y "%%~fF" "%UPLOAD_DIR%\%%~nF.txt" >nul
    echo Collected: src/%%~nF.c -^> upload/%%~nF.txt
)
for %%F in ("%TEST_DIR%\output\*") do (
    copy /y "%%~fF" "%UPLOAD_DIR%\%%~nxF" >nul
    echo Collected: output/%%~nxF
)
for %%F in ("%TEST_DIR%\input\*") do (
    copy /y "%%~fF" "%UPLOAD_DIR%\%%~nxF" >nul
    echo Collected: input/%%~nxF
)

echo Collection complete. Files are stored in %UPLOAD_DIR%
exit /b 0
