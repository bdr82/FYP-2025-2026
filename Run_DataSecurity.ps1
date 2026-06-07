Set-Location -LiteralPath $PSScriptRoot
Start-Process -FilePath (Join-Path $PSScriptRoot "DataSecurity.exe") -WorkingDirectory $PSScriptRoot
