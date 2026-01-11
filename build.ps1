$ErrorActionPreference = "Stop"

$optFlags = "-O3"
$out = if ($isWindows) { "dynac.exe" } else { "dynac" }

Write-Host "building dynac..." -ForegroundColor Cyan

gcc src/compiler/main.c `
    -o $out `
    -I src/compiler `
    $optFlags

if ($LASTEXITCODE -eq 0) {
    Write-Host "build success: $out" -ForegroundColor Green
} else {
    Write-Host "build fail" -ForegroundColor Red
    exit 1
}
