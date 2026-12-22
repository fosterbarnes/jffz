#requires -Version 7.0
param([Alias('h')][switch]$Help, [switch]$x64, [switch]$arm64)
if ($Help) { Write-Host 'build.ps1 [-x64] [-arm64]: Release build in build\<platform>\Release, for both platforms by default'; return }
. "$PSScriptRoot\scriptHelper.ps1"
foreach ($target in (getBuildTargets -x64:$x64 -arm64:$arm64)) {
    buildSolution $target Release
    $app = getAppFolder $target Release
    # Both licenses have to travel with the app.
    Copy-Item -LiteralPath "$repoRoot\LICENSE", "$repoRoot\NOTICE.md" -Destination $app
    Write-Host "Built $app"
}
closeOut 3
