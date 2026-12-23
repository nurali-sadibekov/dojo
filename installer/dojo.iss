#define AppVersion "1.1.0"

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

[Files]
Source: "..\dojo.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\fonts\JetBrainsMonoNerdFontMono-Regular.ttf"; DestDir: "{autofonts}"; FontInstall: "JetBrainsMono NFM"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "..\fonts\OFL.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Dojo"; Filename: "{app}\dojo.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\Dojo"; Filename: "{app}\dojo.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\dojo.exe"; WorkingDir: "{app}"; Description: "Launch Dojo"; Flags: postinstall nowait skipifsilent

[UninstallDelete]
Type: files; Name: "{app}\dojo.cfg"

[Code]
var
  DataPage: TInputDirWizardPage;
  OldFolder: String;

procedure InitializeWizard;
begin
  DataPage := CreateInputDirPage(wpSelectDir, 'Select Data Folder', 'Where should Dojo keep your data?',
    'Your todos, goals, books, notes and finance records are saved in this folder. ' +
    'Updating or uninstalling Dojo does not delete them.', False, 'Dojo');
  DataPage.Add('');
  OldFolder := GetPreviousData('DataDir', ExpandConstant('{userappdata}\Dojo'));
  DataPage.Values[0] := GetPreviousData('DataDir', ExpandConstant('{userdocs}\Dojo'));
end;

procedure RegisterPreviousData(PreviousDataKey: Integer);
begin
  SetPreviousData(PreviousDataKey, 'DataDir', DataPage.Values[0]);
end;

function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo,
  MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
begin
  Result := MemoDirInfo + NewLine + NewLine + 'Data folder:' + NewLine + Space + DataPage.Values[0];
  if MemoTasksInfo <> '' then
    Result := Result + NewLine + NewLine + MemoTasksInfo;
end;

function DataFileName(Index: Integer): String;
begin
  case Index of
    0: Result := 'todos.dat';
    1: Result := 'goals.dat';
    2: Result := 'books.dat';
    3: Result := 'notes.dat';
    4: Result := 'finance.dat';
  else
    Result := 'dojo.dat';
  end;
end;

function HasData(Folder: String): Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 0 to 5 do
    if FileExists(AddBackslash(Folder) + DataFileName(I)) then
      Result := True;
end;

function CopyData(Source, Target: String): Boolean;
var
  I: Integer;
  Name: String;
begin
  Result := True;
  for I := 0 to 5 do
  begin
    Name := DataFileName(I);
    if FileExists(AddBackslash(Source) + Name) then
      if not CopyFile(AddBackslash(Source) + Name, AddBackslash(Target) + Name, True) then
        Result := False;
  end;
  if not Result then
    for I := 0 to 5 do
      DeleteFile(AddBackslash(Target) + DataFileName(I));
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Folder: String;
begin
  if CurStep <> ssPostInstall then
    exit;

  Folder := DataPage.Values[0];
  if not ForceDirectories(Folder) then
    SuppressibleMsgBox('Could not create the data folder:' + #13#10 + Folder, mbError, MB_OK, IDOK);

  { Carry data over from the previous folder. A folder that already has data is left alone. }
  DeleteFile(AddBackslash(OldFolder) + 'diary.dat');
  DeleteFile(AddBackslash(Folder) + 'diary.dat');

  if not HasData(Folder) and HasData(OldFolder) then
    if not CopyData(OldFolder, Folder) then
    begin
      SuppressibleMsgBox('Could not copy your data to the new folder. Dojo will keep using:' + #13#10 + OldFolder,
        mbError, MB_OK, IDOK);
      Folder := OldFolder;
    end;

  SaveStringsToUTF8File(ExpandConstant('{app}\dojo.cfg'), [Folder], False);
end;
