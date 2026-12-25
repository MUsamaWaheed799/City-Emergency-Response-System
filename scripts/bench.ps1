# Benchmarks on this computer -> data\benchmark_results.csv
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
& .\build\backend\cers_bench.exe data\benchmark_results.csv 10
if ($LASTEXITCODE -ne 0) { throw 'Benchmark failed' }
