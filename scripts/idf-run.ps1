param(
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$IdfArguments
)

$ErrorActionPreference = 'Stop'

if (-not $IdfArguments -or $IdfArguments.Count -eq 0) {
    throw 'Usage: .\scripts\idf-run.ps1 <idf.py arguments>'
}

. (Join-Path $PSScriptRoot 'idf-env.ps1')

idf.py @IdfArguments
exit $LASTEXITCODE
