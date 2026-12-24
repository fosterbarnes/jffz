#requires -Version 7.0
# Tests pushing and releasing in a throwaway repo with real Git, a fake GitHub and fake builds.
param([Alias('h')][switch]$Help)
if ($Help) { Write-Host 'testScripts.ps1: tests the push and release scripts. Nothing leaves this PC, and the app is not built.'; return }
$ErrorActionPreference = 'Stop'
$source = Split-Path $PSScriptRoot
$root = Join-Path ([IO.Path]::GetTempPath()) "jffz-scripts-$([guid]::NewGuid())"
$saved = @{}
foreach ($name in 'PATH', 'GIT_ALLOW_PROTOCOL', 'BASE_BUILD_PIPELINE') { $saved[$name] = [Environment]::GetEnvironmentVariable($name) }
$mock = @{ item = $null; latest = $null; builds = 0; tests = 0; writes = 0; nextId = 10; login = 'fosterbarnes' }

function expect {
    param($Condition, [string]$Message)
    if (-not $Condition) { throw "Test failed: $Message" }
}
function rejects {
    param([scriptblock]$Action, [string]$Pattern)
    try { & $Action | Out-Null } catch {
        if ($_.Exception.Message -notmatch $Pattern) { throw }
        return
    }
    throw "Expected an error matching '$Pattern'"
}
function localGit {
    git @args
    if ($LASTEXITCODE) { throw "git $args failed" }
}
function getHead { localGit rev-parse HEAD }
function getPushed { (localGit ls-remote origin refs/heads/main).Split("`t")[0] }
function getVersion { (Get-Content .version/version -Raw).Trim() }

# Answers like the GitHub CLI and keeps the release in memory.
function gh {
    $global:LASTEXITCODE = 0
    $path = $args[1]
    $entry = $mock.item
    if ($args -contains '--paginate') {
        foreach ($one in $mock.latest, $entry) { if ($one) { $one | ConvertTo-Json -Depth 5 -Compress } }
        return
    }
    if ($path -eq 'user') { return @{ login = $mock.login } | ConvertTo-Json }
    $method = $args[3]
    if ($method -eq 'GET') { return ($path.EndsWith('/latest') ? $mock.latest : $entry) | ConvertTo-Json -Depth 5 }
    $mock.writes++
    if ($path.StartsWith('https://uploads.github.com/')) {
        $name = $path.Split('=')[-1]
        if ($mock.failUpload -and $name -like '*arm64*') { throw 'Upload interrupted' }
        $hash = (Get-FileHash -LiteralPath $args[5]).Hash.ToLowerInvariant()
        $entry.assets += @{ name = $name; id = $mock.nextId++; state = 'uploaded'; digest = "sha256:$hash" }
    } elseif ($method -eq 'DELETE') {
        $entry.assets = @($entry.assets | Where-Object id -NE $path.Split('/')[-1])
        return
    } else {
        $data = ($input -join '') | ConvertFrom-Json -AsHashtable
        if ($method -eq 'POST') {
            expect ($data.draft -and -not $entry) 'a release must start as a draft'
            $mock.item = $entry = @{ id = 5; assets = @(); html_url = 'https://example.test' }
        }
        foreach ($key in $data.Keys) { $entry[$key] = $data[$key] }
        if (-not $entry.draft) {
            expect ($entry.assets.Count -eq 4) 'published before every upload'
            if ($mock.disconnect) { throw 'Disconnected after publication' }
        }
    }
    $entry | ConvertTo-Json -Depth 5
}

Push-Location
try {
    if ($env:GIT_DIR -or $env:GIT_WORK_TREE -or $env:GIT_INDEX_FILE) { throw 'Run outside a Git hook.' }
    $env:GIT_ALLOW_PROTOCOL = 'file'
    # Keeps the scripts from opening the browser or closing the window.
    $env:BASE_BUILD_PIPELINE = '1'
    $repo = Join-Path $root 'test checkout'
    foreach ($folder in '.scripts', '.version') { New-Item -ItemType Directory -Path "$repo/$folder" -Force | Out-Null }
    Set-Location $repo
    foreach ($file in '.gitignore', '.gitattributes', 'README.md', '.version/version') { Copy-Item "$source/$file" $file }
    Copy-Item "$PSScriptRoot/*.ps1" .scripts
    Set-Content .scripts/test.ps1 @'
$mock.tests++
if ($mock.failTests) { throw 'Tests failed' }
if ($mock.editDuringTests) { Set-Content change.txt 'edited during the tests' }
'@
    # The files hold the commit they were built from, like the real apps do.
    Set-Content .scripts/buildInstaller.ps1 @'
. "$PSScriptRoot\scriptHelper.ps1"
$mock.builds++
if ($mock.failBuild) { throw 'Build failed' }
if ($mock.editDuringBuild) { Set-Content change.txt 'edited during the build' }
New-Item -ItemType Directory $publishFolder -Force | Out-Null
foreach ($target in $buildTargets) {
    foreach ($kind in 'Installer', 'Portable') {
        Set-Content "$publishFolder\$(getAssetName $kind $target)" "$kind $($target.Architecture) $(git rev-parse HEAD)"
    }
}
'@
    New-Item -ItemType File -Path "$root/ISCC.exe" | Out-Null
    $env:PATH = "$root;$env:PATH"
    localGit init -q -b main
    localGit config core.hooksPath "$root/no-hooks"
    localGit config commit.gpgSign false
    localGit config core.autocrlf false
    localGit config user.name test
    localGit config user.email test@example.test
    localGit init -q --bare "$root/origin.git"
    $url = 'https://github.com/fosterbarnes/jffz'
    localGit remote add origin $url
    localGit config "url.$root/origin.git.insteadOf" $url
    localGit add --all
    localGit commit -qm initial
    localGit push -q -u origin main
    $old = getVersion
    localGit push -q origin "HEAD:refs/tags/v$old"
    $mock.latest = @{ tag_name = "v$old"; draft = $false; prerelease = $false; id = 1 }
    $agent = './.scripts/agentPush.ps1'
    $state = '.scripts/releaseState.json'

    Write-Host '--- ordinary pushes'
    $first = getHead
    rejects { & $agent } 'Nothing to commit'
    Set-Content change.txt ordinary
    rejects { & $agent } 'Missing commit.md'
    foreach ($bad in 'bad', '[a > x; b > y; c > z]', "[a > caf$([char]0xe9)]", "[a > $('x' * 95)]", "v$old ggGg [a > b]") {
        Set-Content commit.md $bad
        rejects { & $agent } 'Invalid subject'
    }
    Set-Content commit.md "[a > b]`nno blank line"
    rejects { & $agent } 'blank line'
    Set-Content commit.md '[tests > cover uploads]'
    rejects { & $agent -AmendCommit $first } 'needs -Release'
    localGit add -f commit.md
    rejects { & $agent } 'staged or tracked'
    localGit rm -q --cached commit.md
    & $agent -DryRun
    expect ((getHead) -eq $first -and (Test-Path commit.md)) 'a dry run changes nothing'
    & $agent
    expect (-not (Test-Path commit.md) -and -not $mock.builds -and -not $mock.tests) 'an ordinary push only pushes'
    expect ((getHead) -ne $first -and (getHead) -eq (getPushed) -and -not (localGit log -1 --format=%b)) 'ordinary push'
    Set-Content change.txt manual
    & ./.scripts/push.ps1 'any message works'
    expect ((localGit log -1 --format=%s) -eq 'any message works' -and (getHead) -eq (getPushed)) 'manual push'
    Set-Content change.txt again
    Set-Content commit.md "manual title`n`nBody"
    & ./.scripts/push.ps1
    expect ((localGit log -1 --format=%b) -match 'Body' -and -not (Test-Path commit.md)) 'manual push with commit.md'
    rejects { & ./.scripts/push.ps1 -Force } 'Force'

    Write-Host '--- versions'
    foreach ($names in @('major', '+', '-+'), @('minor', '++', '-++'), @('patch', '+++', '-+++')) {
        $results = foreach ($name in $names) { & ./.scripts/newVersion.ps1 $name; getVersion; localGit restore . }
        expect (@($results | Select-Object -Unique).Count -eq 1 -and $results[0] -ne $old) $names[0]
    }

    Write-Host '--- release checks'
    & ./.scripts/newVersion.ps1 patch
    $v = getVersion
    $before = getHead
    Set-Content commit.md "v$v ggGg [fix > keep zones; feat. > add bar]`n`nPrivate explanation"
    rejects { & $agent } 'version changed'
    rejects { & $agent -Release } 'empty release.md'
    Set-Content release.md ''
    rejects { & $agent -Release } 'empty release.md'
    Set-Content release.md 'Private explanation'
    rejects { & $agent -Release } 'repeats the commit'
    Set-Content release.md '- Kept zones in place.'
    rejects { & ./.scripts/pushRelease.ps1 } 'Commit and push'
    rejects { & $agent -Release -AmendCommit $before } 'can be amended'
    $mock.login = 'someone-else'
    rejects { & $agent -Release } 'Sign in'
    $mock.login = 'fosterbarnes'
    localGit push -q origin "HEAD:refs/tags/v$v"
    rejects { & $agent -Release } 'already exists on another commit'
    localGit push -q origin ":refs/tags/v$v"
    $mock.item = @{ tag_name = "v$v"; draft = $true; id = 99 }
    rejects { & $agent -Release } 'already has a release'
    $mock.item = $null
    $readmeBefore = (Get-FileHash README.md).Hash
    & $agent -Release -DryRun
    expect (-not $mock.writes -and -not $mock.builds -and -not $mock.tests -and -not (Test-Path $state) -and
        (Get-FileHash README.md).Hash -eq $readmeBefore) 'a release dry run changes nothing'

    Write-Host '--- failed tests and builds'
    $mock.failTests = $true
    rejects { & $agent -Release } 'Tests failed'
    $mock.failTests = $false
    $mock.editDuringTests = $true
    rejects { & $agent -Release } 'changed during the tests.*change.txt'
    $mock.editDuringTests = $false
    expect ((getHead) -eq $before -and (Test-Path commit.md) -and -not (Test-Path $state) -and
        -not (localGit diff --cached --name-only)) 'nothing is committed before the tests pass'
    $mock.failBuild = $true
    rejects { & $agent -Release } 'Build failed'
    $failed = getHead
    expect ((localGit rev-parse HEAD^) -eq $before -and (getPushed) -eq $before -and -not (Test-Path commit.md) -and
        (Test-Path release.md) -and (Test-Path $state)) 'a failed build leaves an unpushed commit'
    expect (localGit show HEAD:README.md | Select-String "download/v$v/") 'the release commit has the README links'
    $tests = $mock.tests
    rejects { & $agent -Release } 'Build failed'
    expect ($mock.tests -eq $tests -and (getHead) -eq $failed) 'retrying a build does not repeat the tests'
    rejects { & $agent -Release -AmendCommit $failed } 'there has to be a fix'
    Set-Content change.txt corrected
    rejects { & $agent -Release } 'new changes on top'
    rejects { & $agent -Release -AmendCommit $before } 'can be amended'
    Set-Content commit.md "v$v otherName [fix > keep zones]"
    rejects { & $agent -Release -AmendCommit $failed } 'codename has to stay'
    Remove-Item commit.md
    $mock.failBuild = $false
    $mock.editDuringBuild = $true
    rejects { & $agent -Release -AmendCommit $failed } 'Files changed during the release.*change.txt'
    $mock.editDuringBuild = $false
    $released = getHead
    expect ((localGit rev-parse HEAD^) -eq $before -and $released -ne $failed -and $mock.tests -eq $tests + 1 -and
        (localGit show HEAD:change.txt) -eq 'corrected' -and (localGit log -1 --format=%b) -match 'Private') 'amended with the same message'
    expect ((getPushed) -eq $before -and -not $mock.writes) 'files edited during a build are never published'
    localGit restore change.txt

    Write-Host '--- interrupted release'
    localGit config "url.$root/missing.git.pushInsteadOf" $url
    rejects { & $agent -Release } 'push'
    localGit config --unset "url.$root/missing.git.pushInsteadOf"
    expect ((getPushed) -eq $before -and (getHead) -eq $released -and -not $mock.writes) 'a failed push keeps the commit and build'
    rejects { & ./.scripts/newVersion.ps1 } 'Finish the pending release'
    rejects { & ./.scripts/push.ps1 } 'Finish the pending release'
    rejects { & $agent } 'Resume the pending release'
    Set-Content change.txt late
    rejects { & $agent -Release -AmendCommit $released } 'can be amended'
    localGit restore change.txt
    $builds = $mock.builds
    $mock.failUpload = $true
    rejects { & $agent -Release } 'Upload interrupted'
    expect ($mock.item.draft -and $mock.builds -eq $builds -and (getPushed) -eq $released) 'resuming reuses the build'
    expect ($mock.item.body.Contains("/compare/v$old...v$v") -and -not $mock.item.body.Contains('Private') -and
        $mock.item.name -ceq "JustFuckingFancyZones v$v ggGg") 'separate notes with a changelog link'
    Set-Content "publish/JustFuckingFancyZones_v${v}_windows-x64.exe" tampered
    rejects { & $agent -Release } 'Upload interrupted'
    expect ($mock.builds -eq $builds + 1 -and (getHead) -eq $released) 'changed downloads are rebuilt'
    $mock.failUpload = $false
    $mock.item.body = 'needs repair'
    $mock.item.assets[0].digest = 'sha256:wrong'
    $mock.disconnect = $true
    rejects { & $agent -Release } 'Disconnected'
    expect (-not $mock.item.draft -and (Test-Path $state)) 'published, but the reply was lost'
    $writes = $mock.writes
    $mock.item.name = 'changed on GitHub'
    rejects { & $agent -Release } 'title or notes'
    $mock.item.name = "JustFuckingFancyZones v$v ggGg"
    & $agent -Release
    expect ($mock.writes -eq $writes -and -not (Test-Path $state) -and -not (Test-Path release.md)) 'a public release is only verified'
    foreach ($asset in $mock.item.assets) {
        expect ($asset.digest -eq "sha256:$((Get-FileHash "publish/$($asset.name)").Hash)") "the right $($asset.name) was published"
        expect ((Get-Content "publish/$($asset.name)") -match $released) 'built from the released commit'
    }
    expect (-not (localGit status --porcelain) -and (localGit ls-remote origin "refs/tags/v$v") -match $released) 'tag and clean checkout'

    Write-Host '--- uninterrupted release'
    $mock.disconnect = $false
    $mock.latest = $mock.item
    $mock.item = $null
    $builds = $mock.builds
    & ./.scripts/newVersion.ps1 minor
    Set-Content commit.md "v$(getVersion) nextBuild [feat. > show previews]"
    Set-Content release.md '- Added previews.'
    & $agent -Release
    expect ($mock.builds -eq $builds + 1 -and -not $mock.item.draft -and -not (Test-Path $state) -and
        -not (Test-Path commit.md) -and -not (Test-Path release.md)) 'one build, and all drafts removed'

    Write-Host '--- manual release'
    $mock.latest = $mock.item = $null
    & ./.scripts/newVersion.ps1 major
    & ./.scripts/push.ps1 'only the version'
    Set-Content release.md '- First features.'
    rejects { & ./.scripts/pushRelease.ps1 } 'README buttons are for another version'
    & ./.scripts/prePush.ps1 -ChecksOnly
    & ./.scripts/push.ps1 'manual release'
    $builds = $mock.builds
    & ./.scripts/pushRelease.ps1
    expect ($mock.item.body -eq '- First features.' -and $mock.builds -eq $builds + 1 -and
        $mock.item.name -ceq "JustFuckingFancyZones v$(getVersion)") 'first release without a codename or changelog link'

    Write-Host 'All script tests passed.' -ForegroundColor Green
} finally {
    Pop-Location
    foreach ($name in $saved.Keys) { [Environment]::SetEnvironmentVariable($name, $saved[$name]) }
    if (Test-Path -LiteralPath $root) { Remove-Item -LiteralPath $root -Recurse -Force }
}
