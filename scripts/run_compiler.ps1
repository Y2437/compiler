# run_compiler.ps1 - PowerShell version of run_compiler.sh for Windows.
# Build Compiler with CMake, generate every stage's output, and compare MARS output.
# Results use output/testfileN_category.txt.
# Requirements: CMake, MinGW Makefiles, Java 17 or newer, and mars/mars-2026-BUAA.jar.
# Usage: powershell -ExecutionPolicy Bypass -File scripts\run_compiler.ps1

$ErrorActionPreference = 'Stop'

$ScriptDir = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$BuildDir  = Join-Path $ScriptDir 'build-win'
$OutDir    = Join-Path $ScriptDir 'output'
$Exe       = Join-Path $BuildDir 'Compiler.exe'
$MarsJar   = Join-Path $ScriptDir 'mars\mars-2026-BUAA.jar'
$InputDir  = Join-Path $ScriptDir 'sysy_test\input'
$ExpectDir = Join-Path $ScriptDir 'sysy_test\output'

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw 'cmake was not found in PATH. Install CMake and add its bin directory to PATH.'
}
$java = Get-Command java -ErrorAction SilentlyContinue
if (-not $java) {
    throw 'java was not found in PATH. MARS requires Java 17 or newer.'
}
if (-not (Test-Path $MarsJar -PathType Leaf)) {
    throw "MARS JAR was not found at $MarsJar"
}

Write-Host '===== Building Compiler ====='
if (Test-Path $BuildDir) {
    Remove-Item -Recurse -Force $BuildDir
}
& cmake -S $ScriptDir -B $BuildDir -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DONLINE_JUDGE=OFF
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed' }
& cmake --build $BuildDir
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
Write-Host '===== Build completed ====='

New-Item -ItemType Directory -Force $OutDir | Out-Null
$pass = 0
$fail = 0
$skip = 0

Get-ChildItem -Path (Join-Path $ScriptDir 'sysy_test\src') -Filter 'testfile*.c' | ForEach-Object {
    $name     = $_.BaseName
    $id       = $name -replace '^testfile', ''
    $prefix   = Join-Path $OutDir "${name}_"
    $input    = Join-Path $InputDir "input$id.txt"
    $expect   = Join-Path $ExpectDir "output$id.txt"
    $mips     = "${prefix}mips.txt"
    $actual   = "${prefix}actual.txt"
    $marsErr  = "${prefix}mars_error.txt"
    $errorOut = "${prefix}error.txt"

    Write-Host "===== Testing $name ====="
    Push-Location $ScriptDir
    try {
        cmd /c "`"$Exe`" `"$prefix`" < `"$($_.FullName)`" > NUL 2> NUL"
        $compileExit = $LASTEXITCODE
    } finally {
        Pop-Location
    }

    if ($compileExit -ne 0 -or -not (Test-Path $mips)) {
        Write-Host "[FAIL] ${name}: compiler exited with code $compileExit"
        $script:fail++
        return
    }
    if ((Test-Path $errorOut) -and (Get-Item $errorOut).Length -gt 0) {
        Write-Host "[FAIL] ${name}: errors were reported"
        Get-Content $errorOut | Write-Host
        $script:fail++
        return
    }
    if (-not (Test-Path $input) -or -not (Test-Path $expect)) {
        Write-Host "[SKIP] ${name}: missing input or expected output"
        $script:skip++
        return
    }

    Push-Location $OutDir
    try {
        cmd /c "`"$($java.Source)`" -jar `"$MarsJar`" --no-copyright --max-steps 10000000 `"$mips`" < `"$input`" > `"$actual`" 2> `"$marsErr`""
        $marsExit = $LASTEXITCODE
    } finally {
        Pop-Location
    }

    if ($marsExit -ne 0) {
        Write-Host "[FAIL] ${name}: MARS exited with code $marsExit"
        if (Test-Path $marsErr) { Get-Content $marsErr | Write-Host }
        $script:fail++
        return
    }

    $actualText = Get-Content $actual -Raw
    if (-not $actualText) { $actualText = '' }
    $actualText = ($actualText -replace "`r", '').TrimEnd("`n")

    $expectedText = Get-Content $expect -Raw
    if (-not $expectedText) { $expectedText = '' }
    $expectedText = ($expectedText -replace "`r", '').TrimEnd("`n")

    if ($actualText -ceq $expectedText) {
        Write-Host "[PASS] $name"
        $script:pass++
    } else {
        Write-Host "[FAIL] ${name}: output mismatch"
        Write-Host "Expected: $expect"
        Write-Host "Actual:   $actual"
        $script:fail++
    }
}

Write-Host '=============================='
Write-Host "Passed: $pass. Failed: $fail. Skipped: $skip."
Write-Host "Results are stored in $OutDir"
if ($fail -ne 0) { exit 1 }
