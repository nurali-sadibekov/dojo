#define AppVersion "1.0.0"

[Setup]
AppName=Dojo
AppVersion={#AppVersion}
AppPublisher=Dojo
DefaultDirName={localappdata}\Programs\Dojo
DefaultGroupName=Dojo
PrivilegesRequired=lowest
DisableProgramGroupPage=yes
OutputDir=.
OutputBaseFilename=Dojo_v{#AppVersion}_Setup
Compression=lzma2
SolidCompression=yes
UninstallDisplayName=Dojo
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked

[Dirs]
Name: "{userappdata}\Dojo"

[Files]
Source: "..\dojo.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Dojo"; Filename: "{app}\dojo.exe"; WorkingDir: "{userappdata}\Dojo"
Name: "{autodesktop}\Dojo"; Filename: "{app}\dojo.exe"; WorkingDir: "{userappdata}\Dojo"; Tasks: desktopicon

[Run]
Filename: "{app}\dojo.exe"; WorkingDir: "{userappdata}\Dojo"; Description: "Launch Dojo"; Flags: postinstall nowait skipifsilent
