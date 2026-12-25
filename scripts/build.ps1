# Build the C++ backend (MinGW) and the React frontend
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }
cmake --build build -j 4
if ($LASTEXITCODE -ne 0) { throw 'C++ build failed' }
Push-Location frontend
npm run build
$code = $LASTEXITCODE
Pop-Location
if ($code -ne 0) { throw 'Frontend build failed' }
Write-Host 'Build complete.'
