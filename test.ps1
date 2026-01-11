$ErrorActionPreference = "Stop"

./build.ps1

$dynac = if ($isWindows) { "./dynac.exe" } else { "./dynac" }

Write-Host "`nrunning dynac with test/test.proto..." -ForegroundColor Cyan
$BaseName = "test"
& $dynac test/test.proto --name $BaseName --build

Write-Host "`nrunning rust tests..." -ForegroundColor Cyan
Copy-Item test.rs test/rust/src/bindings.rs -Force

Push-Location test/rust
cargo run
if ($LASTEXITCODE -ne 0) {
    Pop-Location
    Write-Host "rust tests failed." -ForegroundColor Red
    exit 1
}
Pop-Location

Write-Host "`ntests passed." -ForegroundColor Green
