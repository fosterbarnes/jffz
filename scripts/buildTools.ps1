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

function getMSBuild {
    $bin = "$(getVisualStudio)\MSBuild\Current\Bin"
    if ($IsWindows -and (getHostArchitecture) -eq 'arm64' -and (Test-Path "$bin\arm64\MSBuild.exe")) {
        return "$bin\arm64\MSBuild.exe"
    }
    "$bin\amd64\MSBuild.exe"
}

function assertBuildTools {
    param([string[]]$Selected = $configuredTargets, [switch]$Packaging)
    if (!$IsWindows -or !(Test-Path -LiteralPath (getMSBuild))) { throw 'Windows and Visual Studio 2026 are required.' }
    if ($Packaging) { getInnoSetup | Out-Null }
}
