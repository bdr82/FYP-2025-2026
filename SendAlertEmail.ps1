param(
    [string]$To,
    [string]$From,
    [string]$AppPassword,
    [string]$SubjectFile,
    [string]$BodyFile
)
$ErrorActionPreference = 'Stop'
try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $subject = Get-Content -LiteralPath $SubjectFile -Raw
    $body = Get-Content -LiteralPath $BodyFile -Raw
    $securePassword = ConvertTo-SecureString $AppPassword -AsPlainText -Force
    $credential = New-Object System.Management.Automation.PSCredential($From, $securePassword)
    Send-MailMessage -To $To -From $From -Subject $subject -Body $body -SmtpServer 'smtp.gmail.com' -Port 587 -UseSsl -Credential $credential
    exit 0
} catch {
    $_.Exception.Message | Out-File -FilePath (Join-Path $PSScriptRoot 'AlertEmailLastError.txt') -Encoding UTF8
    exit 1
}
