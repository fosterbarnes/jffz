#requires -Version 7.0
param([Alias('h')][switch]$Help)
if ($Help) { Write-Host 'prePush.ps1: everything before a release push: tests, installers and ZIPs in an emptied publish\, README download buttons'; return }
. "$PSScriptRoot\scriptHelper.ps1"

# Rewrites what is between the Quick Reference markers in the README: a row per kind, a button per platform.
function updateReadme {
    $rows = foreach ($kind in 'Installer', 'Portable') {
        $label = $kind -eq 'Installer' ? 'installer' : 'portable ZIP'
        '<tr>'
        foreach ($target in $buildTargets) {
            $asset = "$appURL/releases/download/$tag/$(getAssetName $kind $target)"
            $button = "https://raw.githubusercontent.com/fosterbarnes/res/main/btn/$($target["${kind}Button"])"
            "<td valign=`"top`"><a href=`"$asset`"><img src=`"$button`" width=`"180`" height=`"auto`" alt=`"Windows $($target.Architecture) $label`"/></a></td>"
        }
        '</tr>'
    }
    $table = @('<table border="0">', '<tbody>') + $rows + @('</tbody>', '</table>') -join "`n"
    $parts = [IO.File]::ReadAllText($readme) -split '(<!-- (?:End )?Quick Reference -->)'
    if ($parts.Count -ne 5) { throw 'The README Quick Reference markers are missing.' }
    $parts[2] = "`n$table`n"
    writeFileNoBom -LiteralPath $readme -Content (-join $parts)
}

$previousPipeline = $env:BASE_BUILD_PIPELINE
try {
    $env:BASE_BUILD_PIPELINE = '1'
    & "$PSScriptRoot\test.ps1"
    # pushRelease.ps1 uploads everything in publish\, so nothing old may stay there.
    deleteDir $publishFolder
    & "$PSScriptRoot\buildInstaller.ps1"
} finally {
    $env:BASE_BUILD_PIPELINE = $previousPipeline
}
updateReadme
Write-Host "$projectName $versionContents is ready in publish\. Nothing was committed or pushed."
closeOut 0
