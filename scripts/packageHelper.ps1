# Compilers like to leave the path of the source in the app, and with it the name of the Windows account.
function assertNoHomePath {
    param([Parameter(Mandatory)][string]$Folder)
    foreach ($file in Get-ChildItem -LiteralPath $Folder -Recurse -File -Include '*.exe', '*.dll', '*.com') {
        $bytes = [IO.File]::ReadAllBytes($file.FullName)
        foreach ($encoding in [Text.Encoding]::Latin1, [Text.Encoding]::Unicode) {
            foreach ($path in $HOME, $HOME.Replace('\', '/')) {
                if ($encoding.GetString($bytes).Contains($path, 'OrdinalIgnoreCase')) { throw "$($file.Name) contains the path of your home folder." }
            }
        }
    }
}

# Only replace complete target sets. Keep a rollback copy until every move succeeds.
function installPackagesFromStage($Stage, $Assets) {
    foreach ($asset in $Assets) {
        $source = Get-Item -LiteralPath "$Stage/$($asset.File)" -ErrorAction Stop
        if ($source.PSIsContainer -or !$source.Length) { throw "Invalid package $($asset.File)." }
    }
    $id = $Assets[0].Target
    $suffix = switch ($id.Split('-')[0]) {
        Windows { '(_installer\.exe|_portable\.(zip|exe))' }
        macOS   { '(\.app\.zip|\.dmg)' }
        Linux   { '\.tar\.gz' }
    }
    $pattern = '^' + [regex]::Escape($projectName) + '_v\d+\.\d+\.\d+_' + [regex]::Escape($id) + $suffix + '$'
    $old = @(Get-ChildItem -LiteralPath $publishFolder -File | Where-Object Name -Match $pattern)
    $backup = New-Item -ItemType Directory -Path "$Stage/previous"
    $added = @()
    try {
        foreach ($file in $old) { [IO.File]::Move($file.FullName, "$backup/$($file.Name)") }
        foreach ($asset in $Assets) {
            $file = $asset.File
            [IO.File]::Move("$Stage/$file", "$publishFolder/$file")
            $added += $file
        }
    } catch {
        foreach ($file in $added) { [IO.File]::Move("$publishFolder/$file", "$Stage/$file") }
        foreach ($file in Get-ChildItem -LiteralPath $backup -File) {
            [IO.File]::Move($file.FullName, "$publishFolder/$($file.Name)")
        }
        throw
    }
    foreach ($file in $added) { Write-Host "Made publish/$file" }
}
