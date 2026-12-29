#requires -Version 7.0
param([Alias('h')][switch]$Help)
if ($Help) { Write-Host 'run.ps1: Debug build for this PC, then runs it. It replaces the copy that is running and starts that one again when you quit.'; return }
. "$PSScriptRoot\scriptHelper.ps1"
. "$PSScriptRoot/buildTools.ps1"
. "$PSScriptRoot/buildHelper.ps1"
$id = "Windows-$(getHostArchitecture)"
assertBuildTools $id
assertVersion
$appFolder = "$repoRoot\build\$(getPlatform $id)\Debug"
$app = "$appFolder\jffz.exe"

function getRunningApp { (Get-Process -Name jffz -ErrorAction SilentlyContinue | Select-Object -First 1).Path }

# Asks the running copy to close, and waits until its engine, editor and Settings are gone too.
function closeRunningApp { if (getRunningApp) { Start-Process -FilePath (getRunningApp) -ArgumentList '--close' -Wait } }

$installed = getRunningApp
try {
    # A copy of this build has to go before the build, because its files are in use.
    if ($installed -eq $app) { closeRunningApp; $installed = $null }
    buildSolution $id Debug
    closeRunningApp

    do {
        $action = $null
        $process = Start-Process -FilePath $app -WorkingDirectory $appFolder -PassThru
        Write-Host "=== running $projectName $versionContents Debug === `nq = quit `nr , up arrow = restart"
        while (-not $action -and -not $process.HasExited) {
            Start-Sleep -Milliseconds 50
            try { if (-not [Console]::KeyAvailable) { continue } } catch { continue }
            switch ([Console]::ReadKey($true).Key) {
                { $_ -in 'R', 'UpArrow' } { $action = 'restart' }
                'Q' { $action = 'quit' }
            }
        }
        if ($action) { closeRunningApp }
    } while ($action -eq 'restart')
    if (-not $action -and $process.ExitCode) { throw "$projectName stopped with code $($process.ExitCode)." }
}
catch {
    closeOut $_
    throw
}
finally {
    if ($installed) {
        # It may still be on its way out.
        Get-Process -Name jffz -ErrorAction SilentlyContinue | Wait-Process -Timeout 10 -ErrorAction SilentlyContinue
        if (-not (getRunningApp)) { Start-Process -FilePath $installed }
    }
}
closeOut
