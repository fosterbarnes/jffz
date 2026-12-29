#requires -Version 7.0
param(
    [Parameter(Position=0)]$Target,
    [Parameter(ValueFromRemainingArguments)][object[]]$More,
    [Alias('h')][switch]$Help
)
if ($Help) { Write-Host 'build.ps1 [x64 arm64 | Windows | all]  Build release binaries in publish/build/. Defaults to native.'; return }
. "$PSScriptRoot/scriptHelper.ps1"
trap { closeOut $_; break }
. "$PSScriptRoot/buildTools.ps1"
. "$PSScriptRoot/buildHelper.ps1"

$selected = @(selectTargets $PSBoundParameters)
assertBuildTools $selected
assertVersion
foreach ($id in $selected) {
    buildSolution $id Release
    $folder = "$buildFolder/$($id.ToLowerInvariant())"
    foreach ($file in 'jffz.exe','jffz.Engine.exe','jffz.Editor.exe','Settings/jffz.Settings.exe') {
        if (!(Test-Path -LiteralPath "$folder/$file" -PathType Leaf)) { throw "Missing $file for $id." }
    }
    Copy-Item -LiteralPath "$repoRoot/LICENSE", "$repoRoot/NOTICE.md" -Destination $folder
    Write-Host "Built $folder"
}
closeOut
