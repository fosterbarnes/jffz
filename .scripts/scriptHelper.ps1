#requires -Version 7.0
$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Path $PSScriptRoot -Parent
$projectName = 'JustFuckingFancyZones'
$repoName = 'jffz'
$appPublisher = 'fosterbarnes'
$appURL = "https://github.com/$appPublisher/$repoName"
$ghRepo = "$appPublisher/$repoName"

$solution = "$repoRoot\jffz.slnx"
$buildFolder = "$repoRoot\build"
$publishFolder = "$repoRoot\publish"
$installerScript = "$repoRoot\.installer\jffz.iss"
$readme = "$repoRoot\README.md"
$commitFile = "$repoRoot\commit.md"
$releaseFile = "$repoRoot\release.md"
$stateFile = "$PSScriptRoot\releaseState.json"
$version = "$repoRoot\.version\version"
$versionContents = [IO.File]::ReadAllText($version).Trim()
$tag = "v$versionContents"

# Platform is MSBuild's name for the architecture. The buttons are images in fosterbarnes/res/btn.
$buildTargets = @(
    @{ Architecture = 'x64'; Platform = 'x64'; InstallerButton = 'x64Installer.svg'; PortableButton = 'x64Portable.svg' }
    @{ Architecture = 'arm64'; Platform = 'ARM64'; InstallerButton = 'arm64.svg'; PortableButton = 'arm64Portable.svg' }
)
$weztermExe = (Get-Command wezterm.exe -ErrorAction SilentlyContinue)?.Source

# Both targets, or only the ones asked for.
function getBuildTargets {
    param([switch]$x64, [switch]$arm64)
    @($buildTargets | Where-Object { $x64 -eq $arm64 -or ($x64 ? 'x64' : 'arm64') -eq $_.Architecture })
}

function getHostTarget {
    $architecture = $env:PROCESSOR_ARCHITECTURE -eq 'ARM64' ? 'arm64' : 'x64'
    $buildTargets | Where-Object Architecture -eq $architecture
}

function getAppFolder {
    param([Parameter(Mandatory)][hashtable]$Target, [Parameter(Mandatory)][string]$Configuration)
    "$buildFolder\$($Target.Platform)\$Configuration"
}

function getAssetName {
    param([Parameter(Mandatory)][ValidateSet('Installer', 'Portable')][string]$Kind, [Parameter(Mandatory)][hashtable]$Target)
    "${projectName}_v${versionContents}_windows-$($Target.Architecture).$($Kind -eq 'Installer' ? 'exe' : 'zip')"
}

function writeFileNoBom {
    param([Parameter(Mandatory)][string]$LiteralPath, [Parameter(Mandatory)][string]$Content)
    [IO.File]::WriteAllText($LiteralPath, $Content, [Text.UTF8Encoding]::new($false))
}

function deleteDir {
    param([Parameter(Mandatory)][string]$Path)
    if (Test-Path -LiteralPath $Path) { Remove-Item -LiteralPath $Path -Recurse -Force }
}

function runNativeCommand {
    param([Parameter(Mandatory)][string]$FilePath, [Parameter(Mandatory)]$ArgumentList, [Parameter(Mandatory)][string]$Name)
    & $FilePath @ArgumentList
    if ($LASTEXITCODE) { throw "$Name failed (exit $LASTEXITCODE)." }
}

function getVisualStudio {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    $path = & $vswhere -latest -version '[18.0,19.0)' -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $path) { throw 'Visual Studio 2026 with the C++ tools was not found.' }
    $path
}

function getInnoSetup {
    $iscc = (Get-Command ISCC.exe -ErrorAction SilentlyContinue)?.Source ?? "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
    if (-not (Test-Path -LiteralPath $iscc)) { throw "Inno Setup 6 was not found: $iscc" }
    $iscc
}

# Builds everything in jffz.slnx. The app folder is emptied first, so it only ever holds this build.
function buildSolution {
    param([Parameter(Mandatory)][hashtable]$Target, [Parameter(Mandatory)][string]$Configuration)
    $name = "$Configuration $($Target.Platform)"
    Write-Host "=== building $projectName $versionContents $name ==="
    deleteDir (getAppFolder $Target $Configuration)
    $log = "$buildFolder\logs\$Configuration-$($Target.Platform).log"
    runNativeCommand "$(getVisualStudio)\MSBuild\Current\Bin\amd64\MSBuild.exe" @(
        $solution, '/restore', '/m', '/nologo', '/verbosity:quiet', '/clp:Summary'
        "/p:Configuration=$Configuration", "/p:Platform=$($Target.Platform)", "/flp:LogFile=$log;Verbosity=normal"
    ) "$name build (see $log)"
}

function writeClearedLine {
    param([Parameter(Mandatory)][string]$Text, [Parameter(Mandatory)][int]$PadWidth, [switch]$NoNewline)
    Write-Host "`r$Text$(' ' * [Math]::Max(0, $PadWidth - $Text.Length))" -NoNewline:$NoNewline
}

function closeOut {
    param([int]$Seconds = 5, [switch]$KeepOpen)
    if ($KeepOpen) { return }
    if ($env:BASE_BUILD_PIPELINE) { return }
    if ($Seconds -lt 0) { $Seconds = 0 }
    if ($Seconds -gt 0) {
        $pad = "closing after $Seconds seconds..."
        foreach ($n in $Seconds..1) {
            writeClearedLine -Text "closing after $n seconds..." -PadWidth $pad.Length -NoNewline
            Start-Sleep -Seconds 1
        }
        writeClearedLine -Text 'closing...' -PadWidth $pad.Length
    }
    $caller = $MyInvocation.PSCommandPath
    if ([string]::IsNullOrWhiteSpace($caller)) { return }
    $argv = [Environment]::GetCommandLineArgs()
    $fileArg = $null
    for ($i = 0; $i -lt $argv.Length; $i++) {
        if ("$($argv[$i])" -match '^(?i)-File$|^(?i)-f$') {
            if ($i + 1 -lt $argv.Length) { $fileArg = $argv[$i + 1] }
            break
        }
    }
    if ([string]::IsNullOrWhiteSpace($fileArg)) { return }
    try {
        $fileFull = [IO.Path]::GetFullPath($fileArg)
        $callerFull = [IO.Path]::GetFullPath($caller)
    } catch { return }
    if (-not [string]::Equals($fileFull, $callerFull, [StringComparison]::OrdinalIgnoreCase)) { return }
    try {
        if ($env:SCRIPT_OWN_PANE -and $env:WEZTERM_PANE -and $weztermExe) { & $weztermExe @('cli', 'kill-pane', '--pane-id', $env:WEZTERM_PANE) }
    } catch { }
    [Environment]::Exit(0)
}

function openUrl {
    param([Parameter(Mandatory)][string]$Url)
    Start-Process $Url
}

# The README with this version's download buttons between its Quick Reference markers: a row per kind, a button per platform.
function getReadme {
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
    if ($parts[2].Replace("`r", '') -cne "`n$table`n") { $parts[2] = "`n$table`n" }
    -join $parts
}

function invokeGit { runNativeCommand git $args "git $args" }

# The drafts and the release state may never end up in a commit.
function assertIgnored {
    $files = 'commit.md', 'release.md', '.scripts/releaseState.json', '.scripts/releaseState.json.tmp'
    if (invokeGit ls-files @files) { throw 'A draft or release state file is staged or tracked.' }
    foreach ($file in $files) {
        git check-ignore -q $file
        if ($LASTEXITCODE) { throw "Missing ignore rule for $file." }
    }
}

# commit.md is the next commit message: a subject, a blank line and an optional body.
function readCommit {
    if (-not (Test-Path -LiteralPath $commitFile)) { return }
    $lines = [IO.File]::ReadAllLines($commitFile)
    if (-not $lines.Count -or -not $lines[0].Trim()) { throw 'Empty commit.md.' }
    if ($lines.Count -gt 1 -and $lines[1].Trim()) { throw 'commit.md needs a blank line after the first line.' }
    @{ Subject = $lines[0].Trim(); Body = (($lines | Select-Object -Skip 2) -join "`n").Trim() }
}

function assertSubject {
    param([Parameter(Mandatory)][string]$Subject, [switch]$Release)
    $prefix = $Release ? "$([regex]::Escape($tag)) [a-z]{2,10}[A-Z][a-z]{1,9} " : ''
    $part = '[a-z]+\.? > (?! )[^\[\]>;]+(?<! )'
    if ($Subject.Length -gt 100 -or $Subject -match '[^\x20-\x7E]' -or $Subject -cnotmatch "^$prefix\[$part(?:; $part)?\]$") {
        throw "Invalid subject. Expected $($Release ? "$tag firstSecond " : '')[label > summary] with up to two labels, in 100 plain characters or fewer."
    }
}

function saveCommit {
    param([Parameter(Mandatory)][hashtable]$Notes, [switch]$Amend)
    invokeGit add --all
    assertIgnored
    $options = @(if ($Amend) { '--amend' }; '-m', $Notes.Subject; if ($Notes.Body) { '-m', $Notes.Body })
    invokeGit commit @options
}

# The branch that is checked out, as long as origin is this project on GitHub.
function getPushBranch {
    $origin = @(git config --get-all remote.origin.pushurl)
    if (-not $origin) { $origin = @(git config --get-all remote.origin.url) }
    if ($origin.Count -ne 1 -or $origin[0] -notmatch "^(https://github\.com/|git@github\.com:|ssh://git@github\.com/)$([regex]::Escape($ghRepo))(\.git)?/?$") {
        throw "Expected origin to push to $ghRepo on GitHub."
    }
    $branch = invokeGit branch --show-current
    if (-not $branch) { throw 'No branch is checked out.' }
    $branch
}

function getRemoteHead {
    param([Parameter(Mandatory)][string]$Branch)
    $ref = invokeGit ls-remote origin "refs/heads/$Branch"
    if (-not $ref) { throw "origin has no $Branch branch yet. Push it with push.ps1 first." }
    ($ref -split '\s')[0]
}

function assertAncestor {
    param([Parameter(Mandatory)][string]$Hash)
    git merge-base --is-ancestor $Hash HEAD
    if ($LASTEXITCODE) { throw "This branch does not contain $Hash. Fetch, and check whether the history has split." }
}

function assertPushed {
    param([Parameter(Mandatory)][string]$Branch)
    if ((getRemoteHead $Branch) -cne (invokeGit rev-parse HEAD)) { throw "origin/$Branch does not have the latest commit." }
}

function pushBranch {
    param([Parameter(Mandatory)][string]$Branch)
    invokeGit push --set-upstream origin "HEAD:refs/heads/$Branch"
    assertPushed $Branch
}

Set-Location -LiteralPath $repoRoot
