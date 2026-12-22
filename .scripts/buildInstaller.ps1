#requires -Version 7.0
param([Alias('h')][switch]$Help, [switch]$x64, [switch]$arm64)
if ($Help) { Write-Host 'buildInstaller.ps1 [-x64] [-arm64]: Release build, then the installer and portable ZIP in publish\'; return }
. "$PSScriptRoot\scriptHelper.ps1"
$iscc = (Get-Command ISCC.exe -ErrorAction SilentlyContinue)?.Source ?? "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (-not (Test-Path -LiteralPath $iscc)) { throw "Inno Setup 6 was not found: $iscc" }

$previousPipeline = $env:BASE_BUILD_PIPELINE
try {
    $env:BASE_BUILD_PIPELINE = '1'
    & "$PSScriptRoot\build.ps1" -x64:$x64 -arm64:$arm64
} finally {
    $env:BASE_BUILD_PIPELINE = $previousPipeline
}

New-Item -ItemType Directory -Path $publishFolder -Force | Out-Null
foreach ($target in (getBuildTargets -x64:$x64 -arm64:$arm64)) {
    $installer = getAssetName Installer $target
    $portable = getAssetName Portable $target
    Write-Host "=== packaging $($target.Architecture) ==="
    runNativeCommand $iscc @(
        '/Q', "/DAppVersion=$versionContents", "/DAppPublisher=$appPublisher", "/DAppURL=$appURL"
        "/DArch=$($target.Architecture)", "/DOutputName=$([IO.Path]::GetFileNameWithoutExtension($installer))", $installerScript
    ) "$($target.Architecture) installer"
    Compress-Archive -Path "$(getAppFolder $target Release)\*" -DestinationPath "$publishFolder\$portable" -Force
    Write-Host "Made publish\$installer and publish\$portable"
}
closeOut 0
