$ErrorActionPreference = 'Stop'
$engine = $env:UE_ROOT
if (!$engine) { $engine = "$HOME\Epic Games\UE_5.9" }
$secure = Read-Host 'SunbreakWindows game client secret (local development only)' -AsSecureString
try {
    $env:SUNBREAK_EOS_CLIENT_SECRET = [System.Net.NetworkCredential]::new('', $secure).Password
    & "$engine\Engine\Binaries\Win64\UnrealEditor.exe" "$PSScriptRoot\RelayUE.uproject" -game -windowed -NoSplash
} finally {
    Remove-Item Env:SUNBREAK_EOS_CLIENT_SECRET -ErrorAction SilentlyContinue
    $secure.Dispose()
}
