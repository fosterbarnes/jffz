#requires -Version 7.0
# Commit and push for the agent-push skill, which also decides how the message in buildNotes.txt is written.
param([switch]$Context, [switch]$Quick, [string]$ApprovedRange, [Alias('h')][switch]$Help)
if ($Help) {
    Write-Host @'
agentPush.ps1 -Context [-Quick]   Shows what would be pushed. Run this first.
agentPush.ps1 -Quick              Commits and pushes. The version has to stay the same.
agentPush.ps1                     Runs prePush.ps1, then commits and pushes a new version.
-ApprovedRange <base..tip>        The commits the owner agreed to push, when -Context asks for that.
Tags and GitHub releases are left to the owner.
'@
    return
}
. "$PSScriptRoot\scriptHelper.ps1"

function invokeGit { runNativeCommand git $args "git $args" }

$branch = invokeGit symbolic-ref --short HEAD
$upstream = invokeGit rev-parse --abbrev-ref '@{u}'
if ($upstream -cne "origin/$branch") { throw "Expected origin/$branch as upstream, found $upstream." }
$base = invokeGit rev-parse $upstream
$tip = invokeGit rev-parse HEAD
if ((invokeGit merge-base $base $tip) -ne $base) { throw "$branch is behind $upstream or has split from it." }

$range = "$base..$tip"
$unpushed = @(invokeGit log --reverse --format='%h %s' $range)
$changes = @(invokeGit status --short)
if (-not $unpushed -and -not $changes) { throw 'Nothing to commit or push.' }
$pushedVersion = "$(invokeGit show "${upstream}:.version/version")".Trim()

if ($Context) {
    Write-Host "branch: $branch, version: $versionContents, on ${upstream}: $pushedVersion"
    if ($unpushed) {
        Write-Host "Ask the owner before pushing these commits, then pass -ApprovedRange $range"
        $unpushed
    }
    if ($changes) {
        Write-Host '--- changes'
        $changes
        Write-Host "--- write the message to $buildNotes. Last subjects:"
        invokeGit log -5 --format=%s
    }
    return
}

if ($unpushed -and $ApprovedRange -cne $range) { throw 'There are commits nobody approved yet. Run -Context.' }
if ($Quick -and $versionContents -ne $pushedVersion) { throw "The version changed ($pushedVersion to $versionContents), so this is a release." }
if (-not $Quick -and $versionContents -eq $pushedVersion) { throw 'A release needs a new version. Run newVersion.ps1, or use -Quick.' }
if ($changes) {
    $subject = (readBuildNotes).Subject
    if (-not (testBuildNotesChanged)) { throw 'Write the message to buildNotes.txt first.' }
    $pattern = $Quick ? '^\[[^\[\]]+ > [^\[\]]+\]$' : "^$([regex]::Escape($tag)) [A-Za-z]+ \[[^\[\]]+ > [^\[\]]+\]$"
    if ($subject -cnotmatch $pattern -or $subject.Length -gt 72 -or $subject -match '[^\x20-\x7E]') {
        throw "The subject has to be $($Quick ? '' : "$tag firstSecond ")[label > summary], in 72 plain characters or fewer: $subject"
    }
    if (-not (readBuildNotes).Body) { throw 'buildNotes.txt has no body.' }
}

$previousPipeline = $env:BASE_BUILD_PIPELINE
try {
    $env:BASE_BUILD_PIPELINE = '1'
    if (-not $Quick) { & "$PSScriptRoot\prePush.ps1" }
    if ((invokeGit rev-parse HEAD) -ne $tip) { throw 'The branch changed in the meantime. Run -Context again.' }
    if (invokeGit status --short) {
        if (-not $changes) { throw 'prePush.ps1 changed files. Run -Context again.' }
        & "$PSScriptRoot\push.ps1"
    } else {
        invokeGit push origin $branch
    }
} finally {
    $env:BASE_BUILD_PIPELINE = $previousPipeline
}
Write-Host "--- pushed to $upstream"
invokeGit log --reverse --format='%h %s' --stat "$base..HEAD"
