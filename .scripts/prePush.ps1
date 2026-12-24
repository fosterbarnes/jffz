#requires -Version 7.0
param([switch]$ChecksOnly, [Alias('h')][switch]$Help)
if ($Help) {
    Write-Host @'
prePush.ps1               Tests, README download buttons, then installers and ZIPs in an emptied publish\
prePush.ps1 -ChecksOnly   Only the tests and the README. pushRelease.ps1 builds after the commit.
'@
    return
}
. "$PSScriptRoot\scriptHelper.ps1"

$previousPipeline = $env:BASE_BUILD_PIPELINE
try {
    $env:BASE_BUILD_PIPELINE = '1'
    & "$PSScriptRoot\test.ps1"
    $updated = getReadme
    if ($updated -cne [IO.File]::ReadAllText($readme)) { writeFileNoBom -LiteralPath $readme -Content $updated }
    if (-not $ChecksOnly) {
        deleteDir $publishFolder
        & "$PSScriptRoot\buildInstaller.ps1"
    }
} finally {
    $env:BASE_BUILD_PIPELINE = $previousPipeline
}
Write-Host "$projectName $versionContents passed$($ChecksOnly ? '' : ' and is in publish\'). Nothing was committed or pushed."
closeOut 0
