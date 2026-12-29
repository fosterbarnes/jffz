#requires -Version 7.0
param(
    [Parameter(Position=0)]$Target,
    [Parameter(ValueFromRemainingArguments)][object[]]$More,
    [Alias('h')][switch]$Help
)
if ($Help) { Write-Host 'pack.ps1 [targets separated by spaces]  Build and package in publish/. Default is native. Examples: x64 arm64, Windows, all.'; return }
. "$PSScriptRoot/scriptHelper.ps1"
trap { closeOut $_; break }
. "$PSScriptRoot/buildTools.ps1"
. "$PSScriptRoot/buildHelper.ps1"
. "$PSScriptRoot/packageHelper.ps1"

function packTarget($Id, $Stage, $Assets) {
    $folder = "$buildFolder/$($Id.ToLowerInvariant())"
    $arch = $Id.Split('-')[1]
    if ($IsWindows) { assertNoHomePath $folder }
    foreach ($asset in $Assets) {
        $path = "$Stage/$($asset.File)"
        switch ($asset.Kind) {
            installer {
                $name = [IO.Path]::GetFileNameWithoutExtension($asset.File)
                runNativeCommand (getInnoSetup) @(
                    '/Q', "/O$Stage"
                    "/DAppVersion=$versionContents", "/DAppPublisher=$appPublisher", "/DAppURL=$appURL"
                    "/DArch=$arch", "/DOutputName=$name", "$repoRoot/installer/jffz.iss"
                ) "$arch installer"
            }
            zip { [IO.Compression.ZipFile]::CreateFromDirectory($folder, $path) }
            default { throw "Unknown package format $($asset.Kind)." }
        }
    }
}

$selected = @(selectTargets $PSBoundParameters)
assertDownloads
assertBuildTools $selected -Packaging
& "$PSScriptRoot/build.ps1" @selected
foreach ($id in $selected) {
    $assets = @($downloads | Where-Object Target -eq $id)
    $stage = (New-Item -ItemType Directory -Path "$publishFolder/.pack-$([guid]::NewGuid())" -Force).FullName
    $complete = $false
    try {
        packTarget $id $stage $assets
        installPackagesFromStage $stage $assets
        $complete = $true
    } finally {
        if (!$complete -and (Test-Path -LiteralPath "$stage/previous") -and (Get-ChildItem -LiteralPath "$stage/previous" -File)) {
            Write-Warning "Previous files retained under $stage/previous after rollback failure."
        } else { deleteDir $stage }
    }
}
closeOut
