# Delete saved data (stop the server first). A backup is kept.
Set-Location (Join-Path $PSScriptRoot '..')
if (Test-Path data\state.json) { Move-Item data\state.json data\state.backup.json -Force; Write-Host 'Saved data moved to data\state.backup.json' }
else { Write-Host 'Nothing to reset.' }
