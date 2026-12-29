#requires -Version 7.0
param(
    [Parameter(Position=0)]$Target,
    [Parameter(ValueFromRemainingArguments)][object[]]$More,
    [string]$Filter, [switch]$RefreshReadme,
    [Alias('h')][switch]$Help
)
if ($Help) { Write-Host 'check.ps1 [x64 arm64 | Windows | all] [-Filter text] [-RefreshReadme]  Build Debug for selected targets and run native tests. Default is native.'; return }
. "$PSScriptRoot/scriptHelper.ps1"
trap { closeOut $_; break }
. "$PSScriptRoot/buildTools.ps1"
. "$PSScriptRoot/buildHelper.ps1"

$selected = @(selectTargets $PSBoundParameters)
assertBuildTools $selected
assertVersion
foreach ($id in $selected) {
    buildSolution $id Debug
    if ($id -ne "Windows-$(getHostArchitecture)") {
        Write-Host "$id compiled. Run its tests on a matching Windows host."
        continue
    }
    $platform = getPlatform $id
    $vstest = "$(getVisualStudio)\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe"
    $tests = "$repoRoot\build\tests\$platform\Debug"
    $options = @("/Platform:$platform", "/ResultsDirectory:$repoRoot\build\logs"; if ($Filter) { "/TestCaseFilter:FullyQualifiedName~$Filter" })
    # Engine tests briefly display windows and use a temporary settings directory.
    runNativeCommand $vstest (@("$tests\jffz.Engine.Tests.dll") + $options) 'Engine tests'
    runNativeCommand $vstest (@("$tests\editor\jffz.Editor.Tests.dll") + $options) 'Editor tests'
}
checkDownloadLinks -Refresh:$RefreshReadme
closeOut
