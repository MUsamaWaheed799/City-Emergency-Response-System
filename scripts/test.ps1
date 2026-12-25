# C++ unit tests
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
ctest --test-dir build --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
