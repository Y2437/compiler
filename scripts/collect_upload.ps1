# collect_upload.ps1 - PowerShell version of collect_upload.sh.
# Clear sysy_test/upload, then collect the following files:
#   1. sysy_test/src/*.c  -> upload/<name>.txt
#   2. sysy_test/output/* -> upload/
#   3. sysy_test/input/*  -> upload/
# Usage: powershell -ExecutionPolicy Bypass -File scripts\collect_upload.ps1

$ErrorActionPreference = 'Stop'

$ScriptDir = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$TestDir   = Join-Path $ScriptDir 'sysy_test'
$UploadDir = Join-Path $TestDir 'upload'

if (Test-Path $UploadDir) {
    Remove-Item -Recurse -Force $UploadDir
}
New-Item -ItemType Directory -Force $UploadDir | Out-Null

Get-ChildItem -Path (Join-Path $TestDir 'src') -Filter '*.c' -ErrorAction SilentlyContinue | ForEach-Object {
    $baseName = $_.BaseName
    Copy-Item $_.FullName (Join-Path $UploadDir "$baseName.txt")
    Write-Host "Collected: src/$baseName.c -> upload/$baseName.txt"
}

foreach ($dir in @('output', 'input')) {
    Get-ChildItem -Path (Join-Path $TestDir $dir) -File -ErrorAction SilentlyContinue | ForEach-Object {
        Copy-Item $_.FullName (Join-Path $UploadDir $_.Name)
        Write-Host "Collected: $dir/$($_.Name)"
    }
}

Write-Host "Collection complete. Files are stored in $UploadDir"
