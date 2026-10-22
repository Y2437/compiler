# test_sysy.ps1 - PowerShell version of test_sysy.sh for Windows.
# First, build the reference programs in sysy_test/src with MinGW gcc.
# The compiler options match sysy_test/Makefile and produce out/testfileN.exe.
# Then run each program with input/inputN.txt and compare its output with
# output/outputN.txt after removing carriage returns.
# Usage: powershell -ExecutionPolicy Bypass -File scripts\test_sysy.ps1

$ErrorActionPreference = 'Stop'

$ScriptDir = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$TestDir   = Join-Path $ScriptDir 'sysy_test'
$SrcDir    = Join-Path $TestDir 'src'
$IncDir    = Join-Path $TestDir 'include'
$OutDir    = Join-Path $TestDir 'out'
$InputDir  = Join-Path $TestDir 'input'
$ExpectDir = Join-Path $TestDir 'output'

New-Item -ItemType Directory -Force $OutDir | Out-Null

# ===== Step 1: Build the reference programs =====
$libsysyC   = Join-Path $IncDir 'libsysy.c'
$libsysyH   = Join-Path $IncDir 'libsysy.h'
$libsysyTime = (Get-Item $libsysyC).LastWriteTime

Get-ChildItem -Path $SrcDir -Filter 'testfile*.c' | ForEach-Object {
    $name = $_.BaseName
    $exe  = Join-Path $OutDir "$name.exe"
    $needBuild = (-not (Test-Path $exe)) -or
                 ($_.LastWriteTime -gt (Get-Item $exe).LastWriteTime) -or
                 ($libsysyTime -gt (Get-Item $exe).LastWriteTime)
    if ($needBuild) {
        Write-Host "===== Building $name.exe ====="
        & gcc -O2 -Wall "-I$IncDir" -include $libsysyH -x c $_.FullName -x none $libsysyC -o $exe
        if ($LASTEXITCODE -ne 0) { throw "gcc build failed for $name" }
    }
}

# ===== Step 2: Run each input and compare the output =====
$pass = 0
$fail = 0

Get-ChildItem -Path $InputDir -Filter 'input*.txt' | ForEach-Object {
    $name   = $_.BaseName                    # For example, input1
    $id     = $name -replace '^input', ''    # For example, 1
    $exe    = Join-Path $OutDir "testfile$id.exe"
    $expect = Join-Path $ExpectDir "output$id.txt"

    if (-not (Test-Path $exe)) {
        Write-Host "[SKIP] ${name}: missing executable out/testfile$id.exe"
        return
    }
    if (-not (Test-Path $expect)) {
        Write-Host "[SKIP] ${name}: missing expected output output/output$id.txt"
        return
    }

    $tmp = Join-Path $env:TEMP "sysy_actual_$id.txt"
    cmd /c "`"$exe`" < `"$($_.FullName)`" > `"$tmp`" 2>nul"
    $actual = Get-Content $tmp -Raw
    Remove-Item $tmp -Force
    if (-not $actual) { $actual = '' }
    $actual = ($actual -replace "`r", '').TrimEnd("`n")

    $expected = Get-Content $expect -Raw
    if (-not $expected) { $expected = '' }
    $expected = ($expected -replace "`r", '').TrimEnd("`n")

    if ($actual -ceq $expected) {
        Write-Host "[PASS] testfile$id"
        $script:pass++
    } else {
        Write-Host "[FAIL] testfile$id"
        $script:fail++
    }
}

Write-Host '=============================='
Write-Host "Passed: $pass. Failed: $fail."
if ($fail -ne 0) { exit 1 }
