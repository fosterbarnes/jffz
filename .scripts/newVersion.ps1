#requires -Version 7.0
. "$PSScriptRoot\scriptHelper.ps1"
# $args instead of param(), because PowerShell doesn't pass flags like -++ through.
$flag = "$args".Trim()
if ($flag -in '-h', '--help') {
    Write-Host @'
newVersion.ps1              Patch bump
newVersion.ps1 -+ / +       Major bump
newVersion.ps1 -++ / ++     Minor bump
newVersion.ps1 -+++ / +++   Patch bump
newVersion.ps1 -            Major bump down
newVersion.ps1 --           Minor bump down
newVersion.ps1 ---          Patch bump down
'@
    return
}
if ($flag -notmatch '^(-?\+{1,3}|-{1,3}|)$') { throw "Unknown argument: $flag" }
if ($versionContents -notmatch '^\d+\.\d+\.\d+$') { throw "Not a version: $versionContents" }

$down = $flag -match '^-+$'
$size = $flag ? $flag.Length - [int]($flag.StartsWith('-+')) : 3
$parts = [int[]]($versionContents -split '\.')
if (-not $down) { $parts[$size - 1]++ } elseif ($parts[$size - 1] -gt 0) { $parts[$size - 1]-- } else { throw "$versionContents can't go down there." }
for ($i = $size; $i -lt 3; $i++) { $parts[$i] = 0 }
writeFileNoBom -LiteralPath $version -Content "$($parts -join '.')`n"
Write-Host "Version $versionContents -> $($parts -join '.')"
closeOut 0
