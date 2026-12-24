# JustFuckingFancyZones

Just FancyZones, on its own (with some added stuff). Drag windows into zone layouts, snap them with the keyboard, and edit your zones, without installing a whole utility suite. Windows only.

<!-- Quick Reference -->
<table border="0">
<tbody>
<tr>
<td valign="top"><a href="https://github.com/fosterbarnes/jffz/releases/download/v0.1.1/JustFuckingFancyZones_v0.1.1_windows-x64.exe"><img src="https://raw.githubusercontent.com/fosterbarnes/res/main/btn/x64Installer.svg" width="180" height="auto" alt="Windows x64 installer"/></a></td>
<td valign="top"><a href="https://github.com/fosterbarnes/jffz/releases/download/v0.1.1/JustFuckingFancyZones_v0.1.1_windows-arm64.exe"><img src="https://raw.githubusercontent.com/fosterbarnes/res/main/btn/arm64.svg" width="180" height="auto" alt="Windows arm64 installer"/></a></td>
</tr>
<tr>
<td valign="top"><a href="https://github.com/fosterbarnes/jffz/releases/download/v0.1.1/JustFuckingFancyZones_v0.1.1_windows-x64.zip"><img src="https://raw.githubusercontent.com/fosterbarnes/res/main/btn/x64Portable.svg" width="180" height="auto" alt="Windows x64 portable ZIP"/></a></td>
<td valign="top"><a href="https://github.com/fosterbarnes/jffz/releases/download/v0.1.1/JustFuckingFancyZones_v0.1.1_windows-arm64.zip"><img src="https://raw.githubusercontent.com/fosterbarnes/res/main/btn/arm64Portable.svg" width="180" height="auto" alt="Windows arm64 portable ZIP"/></a></td>
</tr>
</tbody>
</table>
<!-- End Quick Reference -->

## What's added

- **Move window between zones:** Next zone and Previous zone shortcuts (default `Win+Ctrl+Alt+.` and `Win+Ctrl+Alt+,`) move the focused window to zone 1, 2, 3 and back. It wraps to zone 1 on the same monitor, or carries on to the next monitor if you tick the box.
- **Set zone number:** right-click a zone in the layout editor and pick "Set zone number". The zone that had that number takes the old one.
- **Per-window zone memory:** apps can tag each window so it returns to its own last zone, instead of every window of an app sharing one, or keep utility windows out of zone history entirely.
- **Standalone installer:** dark themed, optional Start Menu and desktop shortcuts, can launch the app when it finishes. Downloads the .NET Desktop Runtime 10 if it's missing.

## Requirements

- Windows 10 or 11, x64 or ARM64
- .NET Desktop Runtime 10 (the installer gets it for you; the portable ZIP needs it installed)

## Settings

Settings, layouts and logs live in `%LOCALAPPDATA%\JustFuckingFancyZones`. Updating from an older version moves its settings, layouts and startup entry over and keeps the originals in `old-settings`.

## Building

You need Windows long paths turned on, plus:

- Visual Studio 2026 (it offers to install the parts listed in `.vsconfig`) and PowerShell 7
- Inno Setup 6.7 for the installers, GitHub CLI for releases

Open `jffz.slnx`, or use the scripts in `.scripts`:

- `.run.ps1`: Debug build, then runs it (q quits, r restarts)
- `test.ps1`: Debug build, then the tests
- `build.ps1`: Release build in `build\<platform>\Release`
- `buildInstaller.ps1`: Release build, then the installers and portable ZIPs in `publish`

For a release: `newVersion.ps1`, `prePush.ps1 -ChecksOnly`, `push.ps1`, then `pushRelease.ps1`, which builds that commit and publishes it with the notes in `release.md`.

## Credits

Built on FancyZones from [PowerToys](https://github.com/microsoft/PowerToys), used under the MIT license. See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
