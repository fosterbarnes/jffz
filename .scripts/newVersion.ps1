#requires -Version 7.0
. "$PSScriptRoot\scriptHelper.ps1"
# $args instead of param(), because PowerShell doesn't pass flags like -++ through.
$flag = "$args".Trim()
# At a prompt PowerShell drops a lone --, so look for it in what was typed.
if (-not $flag -and "$($MyInvocation.Statement)" -match '\s--\s*$') { $flag = '--' }
if ($flag -in '-h', '--help') {
    Write-Host @'
newVersion.ps1                      Patch bump
newVersion.ps1 major / + / -+       Major bump
newVersion.ps1 minor / ++ / -++     Minor bump
newVersion.ps1 patch / +++ / -+++   Patch bump
newVersion.ps1 -                    Major bump down
newVersion.ps1 --                   Minor bump down
newVersion.ps1 ---                  Patch bump down
'@
    return
}
$names = @{ major = '+'; minor = '++'; patch = '+++' }
if ($names[$flag]) { $flag = $names[$flag] }
if ($flag -notmatch '^(-?\+{1,3}|-{1,3}|)$') { throw "Unknown argument: $flag" }
if (Test-Path -LiteralPath $stateFile) { throw 'Finish the pending release before changing the version.' }
if ($versionContents -notmatch '^\d+\.\d+\.\d+$') { throw "Not a version: $versionContents" }

$down = $flag -match '^-+$'
$size = $flag ? $flag.Length - [int]($flag.StartsWith('-+')) : 3
$parts = [int[]]($versionContents -split '\.')
if (-not $down) { $parts[$size - 1]++ } elseif ($parts[$size - 1] -gt 0) { $parts[$size - 1]-- } else { throw "$versionContents can't go down there." }
for ($i = $size; $i -lt 3; $i++) { $parts[$i] = 0 }
writeFileNoBom -LiteralPath $version -Content "$($parts -join '.')`n"
Write-Host "Version $versionContents -> $($parts -join '.')"
closeOut 0
