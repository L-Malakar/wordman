; Inno Setup script - Word-Man installer.
; CI compiles this against the staged Wordman/ package folder (the exact
; same files that go into the zip), producing Wordman_v<version>-setup.exe:
; a standard Windows wizard - license page, install-folder choice, the
; desktop-shortcut checkbox, launch on finish - plus a real uninstaller
; in Windows "Apps & features". Files the game creates later (saves in
; main\Data\User_data, error.log) are not installed files, so the
; uninstaller leaves saves behind; delete them by hand to reset progress.

; The version lives in ONE place: core/lib/header/version.h. CI extracts it
; and passes it as /DAppVersion=x.y.z, so the zip and the setup exe can
; never drift apart again. This fallback is only for a bare ISCC run and
; must be kept in sync with version.h (verify_source.py enforces it).
#ifndef AppVersion
  #define AppVersion "0.1.5"
#endif

[Setup]
AppId={{B7E3A1C2-5D4F-4E6A-9C8B-1A2D3F4E5B6C}
AppName=Word-Man
AppVersion={#AppVersion}
AppPublisher=L-Malakar
AppPublisherURL=https://github.com/L-Malakar/Wordman
AppSupportURL=https://github.com/L-Malakar/Wordman/issues
DefaultDirName={autopf}\Wordman
DefaultGroupName=Word-Man
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE
SetupIconFile=..\main\assets\graphic\game\app.ico
UninstallDisplayName=Word-Man {#AppVersion}
UninstallDisplayIcon={app}\Wordman.exe
OutputDir=..
OutputBaseFilename=Wordman_v{#AppVersion}-setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
MinVersion=10.0
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; \
    GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "..\Wordman\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion

[Icons]
Name: "{autoprograms}\Word-Man"; Filename: "{app}\Wordman.exe"; \
    Comment: "Word-Man - the Pac-Man game with a mix of word-finding"
Name: "{autodesktop}\Word-Man"; Filename: "{app}\Wordman.exe"; \
    Tasks: desktopicon; Comment: "Word-Man - the Pac-Man game with a mix of word-finding"

[Run]
Filename: "{app}\Wordman.exe"; Description: "{cm:LaunchProgram,Word-Man}"; \
    Flags: nowait postinstall skipifsilent
