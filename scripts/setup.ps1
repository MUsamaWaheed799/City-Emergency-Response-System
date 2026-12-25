# Check tools and install frontend dependencies
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
foreach ($t in 'g++','cmake','mingw32-make','node','npm') {
    if (-not (Get-Command $t -ErrorAction SilentlyContinue)) { throw "'$t' was not found on PATH. See README, section Install." }
}
Set-Location frontend
npm ci
if ($LASTEXITCODE -ne 0) { throw 'npm ci failed' }
Write-Host 'Frontend dependencies installed.'
