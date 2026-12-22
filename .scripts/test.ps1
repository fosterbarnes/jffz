#requires -Version 7.0
param([Alias('h')][switch]$Help, [string]$Filter)
if ($Help) { Write-Host 'test.ps1 [-Filter <text in the test name>]: Debug build for this PC, then the engine and editor tests'; return }
. "$PSScriptRoot\scriptHelper.ps1"
$target = getHostTarget
buildSolution $target Debug
$vstest = "$(getVisualStudio)\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe"
$tests = "$buildFolder\tests\$($target.Platform)\Debug"
$options = @("/Platform:$($target.Platform)", "/ResultsDirectory:$buildFolder\logs"; if ($Filter) { "/TestCaseFilter:FullyQualifiedName~$Filter" })
# The engine tests open small windows on the desktop for a moment.
runNativeCommand $vstest (@("$tests\jffz.Engine.Tests.dll") + $options) 'Engine tests'
runNativeCommand $vstest (@("$tests\editor\jffz.Editor.Tests.dll") + $options) 'Editor tests'
closeOut 3
