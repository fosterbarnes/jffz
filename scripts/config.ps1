$projectName = 'JustFuckingFancyZones'
$repoName = 'jffz'
$appPublisher = 'fosterbarnes'
$exeName = 'jffz.exe'
$projectType = 'Published'
$targets = @{ Windows = 'x64', 'arm64' }
$supportedTargets = 'Windows-x64', 'Windows-arm64'
$packages = @{ Windows = 'installer', 'zip' }
$solution = "$repoRoot/jffz.slnx"
