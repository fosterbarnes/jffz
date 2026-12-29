function getPlatform($Id) {
    switch ($Id) {
        'Windows-x64' { 'x64' }
        'Windows-arm64' { 'ARM64' }
        default { throw "Unsupported JFFZ target $Id." }
    }
}

function buildSolution($Id, [ValidateSet('Debug','Release')]$Configuration) {
    $platform = getPlatform $Id
    $log = "$repoRoot\build\logs\$Configuration-$platform.log"
    [void][IO.Directory]::CreateDirectory("$repoRoot\build\logs")
    $options = @(
        $solution, '/restore', '/m', '/nologo', '/verbosity:quiet', '/clp:Summary'
        "/p:Configuration=$Configuration", "/p:Platform=$platform", "/flp:LogFile=$log;Verbosity=normal"
    )
    if ($Configuration -eq 'Release') {
        $folder = "$buildFolder/$($Id.ToLowerInvariant())"
        # Only scripted release builds redirect AppDir. Keep IDE and debug paths unchanged.
        $options += "/p:AppDir=$folder/"
        if (Test-Path -LiteralPath $folder) {
            $item = Get-Item -LiteralPath $folder
            if ($item.LinkType -or $item.Parent.LinkType -or $item.Parent.Parent.LinkType -or
                $item.FullName -ne [IO.Path]::GetFullPath($folder)) { throw "Unexpected build path $folder." }
            deleteDir $item.FullName
        }
    }
    Write-Host "=== building $projectName $versionContents $Configuration $platform ==="
    runNativeCommand (getMSBuild) $options "$Configuration $platform build (see $log)"
}
