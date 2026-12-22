#requires -Version 7.0
param([Parameter(Position = 0)][string]$Message, [Alias('f')][switch]$Force, [Alias('n')][switch]$DryRun, [Alias('h')][switch]$Help)
if ($Help) { Write-Host 'push.ps1 [message] [-Force] [-DryRun]: commits everything and pushes. Without a message it uses buildNotes.txt, or asks.'; return }
. "$PSScriptRoot\scriptHelper.ps1"
$notes = if ($Message) { @{ Subject = $Message.Trim(); Body = '' } } elseif (testBuildNotesChanged) { readBuildNotes }
    else { @{ Subject = (Read-Host 'Commit message').Trim(); Body = '' } }
if (-not $notes.Subject) { throw 'A commit message is needed.' }
$branch = "$(git branch --show-current)".Trim()
if (-not $branch) { throw 'No branch is checked out.' }

$commitArgs = @('commit', '-m', $notes.Subject; if ($notes.Body) { '-m', $notes.Body })
$pushArgs = @('push', 'origin', $branch; if ($Force) { '--force' })
if ($DryRun) {
    Write-Host "git add -A`ngit $commitArgs`ngit $pushArgs"
    return
}
runNativeCommand git @('add', '-A') 'git add'
runNativeCommand git $commitArgs 'git commit'
runNativeCommand git $pushArgs 'git push'
if (-not $env:BASE_BUILD_PIPELINE) { openUrl $appURL }
closeOut 0
