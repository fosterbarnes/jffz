#requires -Version 7.0
# Changes the version. The same in every project.
. "$PSScriptRoot/scriptHelper.ps1"
trap { closeOut $_; break }
# $args instead of param(), because PowerShell doesn't pass flags like -++ through.
$flag = "$args".Trim()
# At a prompt PowerShell drops a lone --, so look for it in what was typed.
if (-not $flag -and "$($MyInvocation.Statement)" -match '\s--\s*$') { $flag = '--' }
if ($flag -in '-h', '-help', '--help') {
    Write-Host @'
bump.ps1                      Patch bump
bump.ps1 major / + / -+       Major bump
bump.ps1 minor / ++ / -++     Minor bump
bump.ps1 patch / +++ / -+++   Patch bump
bump.ps1 -                    Major bump down
bump.ps1 --                   Minor bump down
bump.ps1 ---                  Patch bump down
'@
    return
}
$names = @{ major = '+'; minor = '++'; patch = '+++' }
if ($names[$flag]) { $flag = $names[$flag] }
if ($flag -notmatch '^(-?\+{1,3}|-{1,3}|)$') { throw "Unknown argument: $flag" }
if (Test-Path -LiteralPath $stateFile) { throw 'Finish the pending release before changing the version.' }
if ($versionContents -notmatch '^\d+\.\d+\.\d+$') { throw "Not an x.y.z version: '$versionContents'" }

$down = $flag -match '^-+$'
$size = $flag ? $flag.Length - [int]($flag.StartsWith('-+')) : 3
$parts = [int[]]($versionContents -split '\.')
if (-not $down) { $parts[$size - 1]++ } elseif ($parts[$size - 1] -gt 0) { $parts[$size - 1]-- } else { throw "$versionContents can't go down there." }
for ($i = $size; $i -lt 3; $i++) { $parts[$i] = 0 }
setVersion ($parts -join '.')
Write-Host "Version $versionContents -> $($parts -join '.')"
closeOut
