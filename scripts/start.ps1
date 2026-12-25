# Start the system.  -Dev also starts the Vite dev server with hot reload.
param([switch]$Dev, [int]$Port = 8080)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Set-Location $root
$exe = Join-Path $root 'build\backend\cers_server.exe'
if (-not (Test-Path $exe)) { throw 'Backend not built. Run scripts\build.ps1 first.' }
if (-not $Dev) {
    if (-not (Test-Path 'frontend\dist\index.html')) { throw 'Frontend not built. Run scripts\build.ps1 first.' }
    Start-Process "http://127.0.0.1:$Port"
    & $exe --port $Port
    return
}
$server = Start-Process $exe -ArgumentList '--port', $Port -WorkingDirectory $root -PassThru -NoNewWindow
try {
    $env:CERS_API = "http://127.0.0.1:$Port"
    Set-Location frontend
    npm run dev -- --open
} finally {
    if (-not $server.HasExited) { Stop-Process -Id $server.Id }
}
