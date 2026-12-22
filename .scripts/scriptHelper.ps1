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
$buildNotes = "$repoRoot\buildNotes.txt"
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

# buildNotes.txt is the next commit message and the release text: a subject, a blank line, the body.
function readBuildNotes {
    $lines = @(if (Test-Path -LiteralPath $buildNotes) { [IO.File]::ReadAllLines($buildNotes) })
    if ($lines.Count -gt 1 -and $lines[1].Trim()) { throw 'buildNotes.txt needs a blank line after the first line.' }
    @{ Subject = "$($lines | Select-Object -First 1)".Trim(); Body = ($lines | Select-Object -Skip 2 | Out-String).Trim() }
}

# After a push the file still holds that push's message, so it only counts once the subject differs.
function testBuildNotesChanged {
    $subject = (readBuildNotes).Subject
    $last = "$(runNativeCommand git @('log', '-1', '--format=%s') 'git log')".Trim()
    [bool]$subject -and $subject -cne $last
}

Set-Location -LiteralPath $repoRoot
