; Built by .scripts\buildInstaller.ps1, which passes AppVersion, AppPublisher, AppURL, Arch and OutputName.
#define AppName "JustFuckingFancyZones"
#define AppExeName "jffz.exe"
#define OldAppExeName "FancyZones.exe"
#define Repo AddBackslash(SourcePath) + ".."
#define BuildDir Repo + "\build\" + (Arch == "arm64" ? "ARM64" : "x64") + "\Release"
#define DesktopRuntimeUrl "https://aka.ms/dotnet/10.0/windowsdesktop-runtime-win-" + Arch + ".exe"

[Setup]
; Never change AppId: it is how an update finds and replaces the installed copy.
AppId=JustFuckingFancyZones-{#Arch}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}
DefaultDirName={autopf}\{#AppName}
UninstallDisplayIcon={app}\{#AppExeName}
OutputDir={#Repo}\publish
OutputBaseFilename={#OutputName}
ArchitecturesAllowed={#Arch == "arm64" ? "arm64" : "x64compatible"}
ArchitecturesInstallIn64BitMode={#Arch == "arm64" ? "arm64" : "x64compatible"}
WizardStyle=modern dark
WizardBackColor=#1B1B1B
WizardImageBackColor=#1B1B1B
WizardSmallImageBackColor=#1B1B1B
SetupIconFile={#Repo}\.res\icon\icon.ico
WizardImageFile={#Repo}\.res\icon\installer-wizard-large.png
WizardSmallImageFile={#Repo}\.res\icon\installer-wizard-small.png
LicenseFile={#Repo}\LICENSE
DisableWelcomePage=no
DisableProgramGroupPage=yes
PrivilegesRequired=admin
CloseApplications=yes
; The startup entry belongs to the person installing, so it is removed from their account.
UsedUserAreasWarning=no

[Tasks]
Name: startmenuicon; Description: "Create a Start Menu shortcut"; GroupDescription: "{cm:AdditionalIcons}"
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[InstallDelete]
Type: filesandordirs; Name: "{app}\Settings"

[Files]
; First, because PrepareToInstall runs it before anything else is unpacked.
Source: "{#BuildDir}\{#AppExeName}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BuildDir}\*"; DestDir: "{app}"; Excludes: "\{#AppExeName}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExeName}"; Tasks: startmenuicon
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExeName}"; Tasks: desktopicon

; The app adds these itself. "none" writes nothing, so they are only here to be removed.
[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "{#AppName}"; Flags: dontcreatekey uninsdeletevalue
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run"; ValueType: none; ValueName: "{#AppName}"; Flags: dontcreatekey uninsdeletevalue

[Run]
; Moves the settings and startup entry of a version from before the rename.
Filename: "{app}\{#AppExeName}"; Parameters: "--upgrade"; Flags: runasoriginaluser
Filename: "{app}\{#AppExeName}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent runasoriginaluser; Check: not NeedsDesktopRuntime

[UninstallRun]
Filename: "{app}\{#AppExeName}"; Parameters: "--close"; RunOnceId: "Close"
Filename: "{app}\{#AppExeName}"; Parameters: "--no-startup"; RunOnceId: "NoStartup"

[Code]
var
  DownloadPage: TDownloadWizardPage;

function HasDesktopRuntime(DotnetDir: String): Boolean;
var
  FindRec: TFindRec;
begin
  Result := FindFirst(DotnetDir + '\shared\Microsoft.WindowsDesktop.App\10.*', FindRec);
  if Result then
    FindClose(FindRec);
end;

// Native .NET lives in Program Files\dotnet; the x64 build on an arm64 PC needs the runtime in dotnet\x64.
function NeedsDesktopRuntime: Boolean;
var
  Root: String;
begin
  Root := ExpandConstant('{commonpf64}\dotnet');
  if ('{#Arch}' = 'x64') and IsArm64 then
    Root := Root + '\x64';
  Result := not HasDesktopRuntime(Root);
end;

function InstalledValue(Name: String): String;
begin
  if not RegQueryStringValue(HKLM, 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{#emit SetupSetting("AppId")}_is1', Name, Result) then
    Result := '';
end;

procedure InitializeWizard;
begin
  WizardForm.LicenseAcceptedRadio.Checked := True;
  // Setup suggests the folder of the installed copy, which can still carry the old name.
  if CompareText(ExtractFileName(RemoveBackslash(WizardForm.DirEdit.Text)), 'FancyZones') = 0 then
    WizardForm.DirEdit.Text := ExpandConstant('{autopf}\{#AppName}');
  DownloadPage := CreateDownloadPage(SetupMessage(msgWizardPreparing), SetupMessage(msgPreparingDesc), nil);
end;

// Downloads and installs the .NET 10 Desktop Runtime before copying files when it is missing.
function NextButtonClick(CurPageID: Integer): Boolean;
var
  ResultCode: Integer;
begin
  Result := True;
  if (CurPageID <> wpReady) or not NeedsDesktopRuntime then
    Exit;
  DownloadPage.Clear;
  DownloadPage.Add('{#DesktopRuntimeUrl}', 'desktopRuntime.exe', '');
  DownloadPage.Show;
  try
    try
      DownloadPage.Download;
      DownloadPage.SetText('Installing .NET Desktop Runtime 10...', '');
      Result := Exec(ExpandConstant('{tmp}\desktopRuntime.exe'), '/install /quiet /norestart', '',
        SW_SHOW, ewWaitUntilTerminated, ResultCode) and ((ResultCode = 0) or (ResultCode = 1638) or (ResultCode = 3010));
      if not Result then
        SuppressibleMsgBox('Installing the .NET Desktop Runtime failed (code ' + IntToStr(ResultCode) + ').',
          mbCriticalError, MB_OK, IDOK)
      else if (ResultCode <> 3010) and NeedsDesktopRuntime then
      begin
        Result := False;
        SuppressibleMsgBox('The .NET Desktop Runtime installed but is not available yet. Restart Windows and run setup again.',
          mbCriticalError, MB_OK, IDOK);
      end;
    except
      Result := False;
      SuppressibleMsgBox(AddPeriod(GetExceptionMessage), mbCriticalError, MB_OK, IDOK);
    end;
  finally
    DownloadPage.Hide;
  end;
end;

// Closes the running copy. A version from before the rename shares no file names with this one, so its
// own uninstaller removes it first. That leaves its settings and startup entry for --upgrade to move.
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  OldFolder, Uninstaller: String;
  ResultCode, Attempt: Integer;
begin
  Result := '';
  ExtractTemporaryFile('{#AppExeName}');
  Exec(ExpandConstant('{tmp}\{#AppExeName}'), '--close', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);

  OldFolder := InstalledValue('InstallLocation');
  if (OldFolder = '') or not FileExists(AddBackslash(OldFolder) + '{#OldAppExeName}') then
    Exit;
  Uninstaller := RemoveQuotes(InstalledValue('UninstallString'));
  if not Exec(Uninstaller, '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART', '', SW_HIDE, ewWaitUntilTerminated, ResultCode) or (ResultCode <> 0) then
  begin
    Result := 'The old version could not be removed. Uninstall it in Windows Settings, then run this setup again. Your layouts and settings are kept.';
    Exit;
  end;
  // The uninstaller deletes itself just after it reports back.
  for Attempt := 1 to 50 do
  begin
    if not FileExists(Uninstaller) then
      Break;
    Sleep(100);
  end;
end;
