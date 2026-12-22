#requires -Version 7.0
param([Alias('n')][switch]$DryRun, [Alias('h')][switch]$Help)
if ($Help) { Write-Host 'pushRelease.ps1 [-DryRun]: tags this version and publishes publish\ as a GitHub release, with buildNotes.txt as the text'; return }
. "$PSScriptRoot\scriptHelper.ps1"
$assets = foreach ($target in $buildTargets) { foreach ($kind in 'Installer', 'Portable') { "$publishFolder\$(getAssetName $kind $target)" } }
$missing = @($assets | Where-Object { -not (Test-Path -LiteralPath $_) })
if ($missing) { throw "Run prePush.ps1 first. Missing: $($missing -join ', ')" }

$notes = readBuildNotes
$releaseArgs = @('release', 'create', $tag, '--repo', $ghRepo, '--title', ($notes.Subject ? $notes.Subject : $tag)
    if ($notes.Body) { '--notes', $notes.Body } else { '--generate-notes' }) + $assets
if ($DryRun) {
    Write-Host "git tag -f $tag`ngit push origin refs/tags/$tag --force`ngh $releaseArgs"
    return
}
runNativeCommand git @('tag', '-f', $tag) 'git tag'
runNativeCommand git @('push', 'origin', "refs/tags/$tag", '--force') 'git push tag'
runNativeCommand gh $releaseArgs 'gh release create'
openUrl "$appURL/releases/tag/$tag"
closeOut 0
