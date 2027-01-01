# Everything the scripts need to know about this app.
$projectName = 'JustFuckingFancyZones'
$repoName = 'jffz'
$appPublisher = 'fosterbarnes'
$projectType = 'Published'
$architectures = 'x64', 'arm64'
$exeName = 'jffz.exe'
# Never change these: updates would install as a second app.
$appId = @{ x64 = 'JustFuckingFancyZones-x64'; arm64 = 'JustFuckingFancyZones-arm64' }

# --- How the app is compiled

function getVisualStudio {
    $vswhere = "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
    $path = if (Test-Path -LiteralPath $vswhere) {
        & $vswhere -latest -version '[18.0,19.0)' -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    }
    if (!$path) { throw 'Visual Studio 2026 with the C++ tools was not found.' }
    $path
}

function buildSolution($Architecture, $Configuration, $Options) {
    $platform = $Architecture -eq 'arm64' ? 'ARM64' : $Architecture
    $msbuild = "$(getVisualStudio)/MSBuild/Current/Bin/$((getHostArchitecture) -eq 'arm64' ? 'arm64' : 'amd64')/MSBuild.exe"
    $log = "$repoRoot/build/logs/$Configuration-$platform.log"
    New-Item -ItemType Directory -Path (Split-Path $log) -Force | Out-Null
    runNativeCommand $msbuild (@("$repoRoot/jffz.slnx", '/restore', '/m', '/nologo', '/verbosity:quiet', '/clp:Summary'
        "/p:Configuration=$Configuration", "/p:Platform=$platform", "/flp:LogFile=$log;Verbosity=normal") + $Options) "$Architecture $Configuration build (see $log)"
}

function buildDebugApp($Architecture) { buildSolution $Architecture Debug }

function getDebugApp($Architecture) { "$repoRoot/build/$($Architecture -eq 'arm64' ? 'ARM64' : $Architecture)/Debug/$exeName" }

function buildReleaseApp($Architecture, $Folder) {
    # Only these builds go to another folder. Visual Studio and debug builds stay in build/.
    buildSolution $Architecture Release "/p:AppDir=$Folder/"
    foreach ($file in 'jffz.exe', 'jffz.Engine.exe', 'jffz.Editor.exe', 'Settings/jffz.Settings.exe') {
        if (!(Test-Path -LiteralPath "$Folder/$file")) { throw "The $Architecture build has no $file." }
    }
    Copy-Item -LiteralPath "$repoRoot/LICENSE", "$repoRoot/NOTICE.md" -Destination $Folder
}

# What check.ps1 does. Tests only run for the kind of PC this is. The engine tests briefly open windows.
# To run only some tests, set $env:TEST_FILTER to a part of their name.
function checkApp($Architecture) {
    buildSolution $Architecture Debug
    if ($Architecture -ne (getHostArchitecture)) { return }
    $platform = $Architecture -eq 'arm64' ? 'ARM64' : $Architecture
    $vstest = "$(getVisualStudio)/Common7/IDE/CommonExtensions/Microsoft/TestWindow/vstest.console.exe"
    $tests = "$repoRoot/build/tests/$platform/Debug"
    $options = @("/Platform:$platform", "/ResultsDirectory:$repoRoot/build/logs"; if ($env:TEST_FILTER) { "/TestCaseFilter:FullyQualifiedName~$env:TEST_FILTER" })
    runNativeCommand $vstest (@("$tests/jffz.Engine.Tests.dll") + $options) 'Engine tests'
    runNativeCommand $vstest (@("$tests/editor/jffz.Editor.Tests.dll") + $options) 'Editor tests'
}
