# run_compiler.ps1 - PowerShell version of run_compiler.sh for Windows.
# Build Compiler with CMake, then analyze every testfile*.c under sysy_test/src.
# Standard output is written to output/<name>_lexer.txt.
# Standard error is written to output/<name>_error.txt.
# Requirements: cmake and mingw32-make must be available in PATH.
# Windows builds use build-win to avoid overwriting the WSL CMake cache in build.
# Usage: powershell -ExecutionPolicy Bypass -File scripts\run_compiler.ps1

$ErrorActionPreference = 'Stop'

$ScriptDir = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$BuildDir  = Join-Path $ScriptDir 'build-win'
$OutDir    = Join-Path $ScriptDir 'output'
$Exe       = Join-Path $BuildDir 'Compiler.exe'

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw 'cmake was not found in PATH. Install CMake and add its bin directory to PATH.'
}

Write-Host '===== Building Compiler ====='
if (Test-Path $BuildDir) {
    Remove-Item -Recurse -Force $BuildDir
}
& cmake -S $ScriptDir -B $BuildDir -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed' }
& cmake --build $BuildDir
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
Write-Host '===== Build completed ====='

New-Item -ItemType Directory -Force $OutDir | Out-Null

Get-ChildItem -Path (Join-Path $ScriptDir 'sysy_test\src') -Filter 'testfile*.c' | ForEach-Object {
    $name     = $_.BaseName
    $lexerOut = Join-Path $OutDir "${name}_lexer.txt"
    $errOut   = Join-Path $OutDir "${name}_error.txt"
    Write-Host "===== Analyzing $name ====="
    # Use cmd for redirection so the files contain the exact program output.
    cmd /c "`"$Exe`" < `"$($_.FullName)`" > `"$lexerOut`" 2> `"$errOut`"" | Out-Null
}

Write-Host "===== Done. Results are in $OutDir ====="
