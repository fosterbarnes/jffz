#requires -Version 7.0
# This one is JFFZ's own, because its programs only close when jffz.exe --close tells them to.
param([Alias('h')][switch]$Help)
if ($Help) {
    Write-Host @'
_run.ps1: makes a debug build and runs it.
r or up arrow rebuilds and restarts, q quits. If the app was already running, that copy is closed once
the build works, and started again at the end.
'@
    return
}
. "$PSScriptRoot/core/scriptHelper.ps1"
trap { closeOut $_; break }
$architecture = getHostArchitecture
$app = [IO.Path]::GetFullPath((getDebugApp $architecture))

function getRunningApp { (Get-Process -Name jffz -ErrorAction SilentlyContinue | Select-Object -First 1).Path }

# Asks the running copy to close, and waits until its engine, editor and Settings are gone too.
function closeRunningApp { $running = getRunningApp; if ($running) { Start-Process -FilePath $running -ArgumentList '--close' -Wait } }

$installed = getRunningApp
if ($installed -eq $app) { $installed = $null }
try {
    do {
        # The build can't replace files that are in use.
        if ((getRunningApp) -eq $app) { closeRunningApp }
        Write-Host "=== building $projectName $appVersion ==="
        buildDebugApp $architecture
        closeRunningApp
        $process = Start-Process -FilePath $app -WorkingDirectory (Split-Path $app) -PassThru
        [void]$process.Handle # Keeps the exit code readable.
        Write-Host "`n=== running $projectName $appVersion ===`nr , up arrow = rebuild and restart`nq = quit"
        $action = readAction $process
        if (!$action -and $process.ExitCode) { throw "$projectName stopped with code $($process.ExitCode)." }
    } while ($action -eq 'restart')
} finally {
    if ((getRunningApp) -eq $app) { closeRunningApp }
    if ($installed) {
        # It may still be on its way out.
        Get-Process -Name jffz -ErrorAction SilentlyContinue | Wait-Process -Timeout 10 -ErrorAction SilentlyContinue
        if (!(getRunningApp)) { Start-Process -FilePath $installed }
    }
}
closeOut -Seconds 0
