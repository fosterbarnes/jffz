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

Open `jffz.slnx` in Visual Studio or run these commands from the project root in PowerShell 7.

| Command | What it does |
| --- | --- |
| `./scripts/_run.ps1` | Run a debug build. R rebuilds and restarts it, and Q restores the previously running copy. |
| `./scripts/check.ps1` | Build Debug and run the engine and editor tests. Set `$env:TEST_FILTER` to run only the tests with that text in their name. |
| `./scripts/build.ps1` | Build the release apps in `publish/build/windows-<architecture>/`. |
| `./scripts/pack.ps1` | Build and put a versioned installer and portable ZIP in `publish/`. |
| `./scripts/prePush.ps1` | Check, build and pack everything in one go. |

The default is the native architecture. Pass `x64`, `arm64` or `all` to check, build or pack. For example, `./scripts/pack.ps1 all` produces both installers and both ZIPs. Checks compile every selected target and run the tests for the host architecture.

To release, use `scripts/bump.ps1` to update `VERSION`, then `scripts/pushRelease.ps1`. It checks and packs everything, asks for the release notes and updates the download links.

## Credits

Built on FancyZones from [PowerToys](https://github.com/microsoft/PowerToys), used under the MIT license. See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
