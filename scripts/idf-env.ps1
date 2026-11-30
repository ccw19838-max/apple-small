$ErrorActionPreference = 'Stop'

function Resolve-EspIdfActivationScript {
    $configPath = 'C:\Espressif\tools\eim_idf.json'
    if (Test-Path -LiteralPath $configPath) {
        try {
            $config = Get-Content -LiteralPath $configPath -Raw | ConvertFrom-Json
            $selectedId = $config.idfSelectedId
            foreach ($install in $config.idfInstalled) {
                if ($install.id -eq $selectedId -and $install.activationScript) {
                    if (Test-Path -LiteralPath $install.activationScript) {
                        return $install.activationScript
                    }
                }
            }

            foreach ($install in $config.idfInstalled) {
                if ($install.activationScript -and (Test-Path -LiteralPath $install.activationScript)) {
                    return $install.activationScript
                }
            }
        } catch {
        }
    }

    $fallback = 'C:\Espressif\tools\Microsoft.v5.5.3.PowerShell_profile.ps1'
    if (Test-Path -LiteralPath $fallback) {
        return $fallback
    }

    throw 'ESP-IDF activation script was not found. Please check C:\Espressif\tools\eim_idf.json or reinstall ESP-IDF.'
}

$env:IDF_PYTHON_CHECK_CONSTRAINTS = 'no'
$activationScript = Resolve-EspIdfActivationScript
. $activationScript
