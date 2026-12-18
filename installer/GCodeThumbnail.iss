[Setup]
AppId={{E07E4760-1E82-4C6C-A2E5-4A049AF9E578}
AppName=CNC Thumbnails
AppVersion=0.2.0
AppPublisher=GCodeThumbnail
AppPublisherURL=https://github.com/dannab/GCodeThumbnail
DefaultDirName={autopf}\GCodeThumbnail
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0
ChangesAssociations=yes
CloseApplications=no
OutputDir=..\setup-output
OutputBaseFilename=CNC-Thumbnails-Setup-0.2.0-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=CNC Thumbnails
SetupLogging=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"

[CustomMessages]
english.FullInstall=Full installation
italian.FullInstall=Installazione completa
english.CustomInstall=Custom installation
italian.CustomInstall=Installazione personalizzata

[Types]
Name: "full"; Description: "{cm:FullInstall}"
Name: "custom"; Description: "{cm:CustomInstall}"; Flags: iscustom

[Components]
Name: "gcode"; Description: "G-code (NC, TAP, NGC, GCODE)"; Types: full
Name: "stl"; Description: "STL"; Types: full
Name: "obj"; Description: "OBJ"; Types: full

[Files]
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\MESH.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\Release\GCodeThumbnail.dll"; DestDir: "{app}"; Components: gcode; Flags: ignoreversion restartreplace uninsrestartdelete
Source: "..\build\Release\STLThumbnail.dll"; DestDir: "{app}"; Components: stl; Flags: ignoreversion restartreplace uninsrestartdelete
Source: "..\build\Release\OBJThumbnail.dll"; DestDir: "{app}"; Components: obj; Flags: ignoreversion restartreplace uninsrestartdelete

[Registry]
Root: HKLM; Subkey: "Software\Classes\CLSID\{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"; ValueType: string; ValueData: "GCodeThumbnail"; Components: gcode; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\CLSID\{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}\InprocServer32"; ValueType: string; ValueData: "{app}\GCodeThumbnail.dll"; Components: gcode
Root: HKLM; Subkey: "Software\Classes\CLSID\{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}\InprocServer32"; ValueType: string; ValueName: "ThreadingModel"; ValueData: "Apartment"; Components: gcode
Root: HKLM; Subkey: "Software\GCodeThumbnail\Installer"; ValueType: string; ValueName: "gcode"; ValueData: "1"; Components: gcode; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKLM; Subkey: "Software\Classes\.nc\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"; Components: gcode; Check: CanRegister('.nc')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.nc\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"; Components: gcode; Check: CanRegister('.nc')
Root: HKLM; Subkey: "Software\Classes\.tap\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"; Components: gcode; Check: CanRegister('.tap')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.tap\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"; Components: gcode; Check: CanRegister('.tap')
Root: HKLM; Subkey: "Software\Classes\.ngc\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"; Components: gcode; Check: CanRegister('.ngc')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.ngc\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"; Components: gcode; Check: CanRegister('.ngc')
Root: HKLM; Subkey: "Software\Classes\.gcode\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"; Components: gcode; Check: CanRegister('.gcode')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.gcode\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"; Components: gcode; Check: CanRegister('.gcode')
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C41-324A-48BE-AF40-6E908211F101}"; ValueType: string; ValueData: "STLThumbnail"; Components: stl; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C41-324A-48BE-AF40-6E908211F101}\InprocServer32"; ValueType: string; ValueData: "{app}\STLThumbnail.dll"; Components: stl
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C41-324A-48BE-AF40-6E908211F101}\InprocServer32"; ValueType: string; ValueName: "ThreadingModel"; ValueData: "Apartment"; Components: stl
Root: HKLM; Subkey: "Software\GCodeThumbnail\Installer"; ValueType: string; ValueName: "stl"; ValueData: "1"; Components: stl; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKLM; Subkey: "Software\Classes\.stl\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{A2E38C41-324A-48BE-AF40-6E908211F101}"; Components: stl; Check: CanRegister('.stl')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.stl\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{A2E38C41-324A-48BE-AF40-6E908211F101}"; Components: stl; Check: CanRegister('.stl')
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C42-324A-48BE-AF40-6E908211F102}"; ValueType: string; ValueData: "OBJThumbnail"; Components: obj; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C42-324A-48BE-AF40-6E908211F102}\InprocServer32"; ValueType: string; ValueData: "{app}\OBJThumbnail.dll"; Components: obj
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C42-324A-48BE-AF40-6E908211F102}\InprocServer32"; ValueType: string; ValueName: "ThreadingModel"; ValueData: "Apartment"; Components: obj
Root: HKLM; Subkey: "Software\GCodeThumbnail\Installer"; ValueType: string; ValueName: "obj"; ValueData: "1"; Components: obj; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKLM; Subkey: "Software\Classes\.obj\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{A2E38C42-324A-48BE-AF40-6E908211F102}"; Components: obj; Check: CanRegister('.obj')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.obj\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{A2E38C42-324A-48BE-AF40-6E908211F102}"; Components: obj; Check: CanRegister('.obj')

[Code]
const
  GCodeId = '{3AC188E0-5514-48C1-AB0A-5B5B820283D1}';
  StlId = '{A2E38C41-324A-48BE-AF40-6E908211F101}';
  ObjId = '{A2E38C42-324A-48BE-AF40-6E908211F102}';
  HandlerId = '{E357FCCD-A995-4576-B01F-234630154E96}';
  MarkerKey = 'Software\GCodeThumbnail\Installer';

function ExtensionAt(I: Integer): String;
begin
  case I of
    0: Result := '.nc';
    1: Result := '.tap';
    2: Result := '.ngc';
    3: Result := '.gcode';
    4: Result := '.stl';
    5: Result := '.obj';
  end;
end;

function ProviderId(Ext: String): String;
begin
  if Ext = '.stl' then Result := StlId
  else if Ext = '.obj' then Result := ObjId
  else Result := GCodeId;
end;

function ComponentName(Ext: String): String;
begin
  if Ext = '.stl' then Result := 'stl'
  else if Ext = '.obj' then Result := 'obj'
  else Result := 'gcode';
end;

function HandlerPath(Key: String): String;
begin
  Result := Key + '\ShellEx\' + HandlerId;
end;

function Conflicting(Key, Id: String): Boolean;
var V: String;
begin
  Result := RegQueryStringValue(HKCR, HandlerPath(Key), '', V) and
    (V <> '') and (CompareText(V, Id) <> 0);
end;

function CanRegister(Ext: String): Boolean;
var Prog, Id: String;
begin
  Id := ProviderId(Ext);
  Result := False;
  if Conflicting(Ext, Id) or Conflicting('SystemFileAssociations\' + Ext, Id) then Exit;
  if RegQueryStringValue(HKCR, Ext, '', Prog) then
    if (Prog <> '') and Conflicting(Prog, Id) then Exit;
  if RegQueryStringValue(HKCU,
    'Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\' + Ext + '\UserChoice',
    'ProgId', Prog) then
    if (Prog <> '') and Conflicting(Prog, Id) then Exit;
  Result := True;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var I, Count: Integer; Skipped, Ext: String;
begin
  Result := '';
  Count := 0;
  Skipped := '';
  for I := 0 to 5 do begin
    Ext := ExtensionAt(I);
    if WizardIsComponentSelected(ComponentName(Ext)) then begin
      if CanRegister(Ext) then Count := Count + 1
      else Skipped := Skipped + ' ' + Ext;
    end;
  end;
  if Count = 0 then begin
    if ActiveLanguage = 'italian' then
      Result := 'Nessuna estensione disponibile. Selezionare un componente senza conflitti.'
    else Result := 'No available extensions. Select a component without conflicts.';
    Exit;
  end;
  if Skipped <> '' then begin
    Log('Existing thumbnail handlers preserved:' + Skipped);
    if not WizardSilent then begin
      if ActiveLanguage = 'italian' then
        MsgBox('Queste estensioni hanno gia un gestore di miniature e non saranno modificate:' + Skipped, mbInformation, MB_OK)
      else
        MsgBox('Existing thumbnail providers will be preserved for:' + Skipped, mbInformation, MB_OK);
    end;
  end;
end;

procedure RemoveOwned(Key, Id: String);
var P, V: String;
begin
  P := 'Software\Classes\' + HandlerPath(Key);
  if RegQueryStringValue(HKLM, P, '', V) then begin
    if CompareText(V, Id) = 0 then begin
      RegDeleteValue(HKLM, P, '');
      RegDeleteKeyIfEmpty(HKLM, P);
    end;
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var I: Integer; Ext: String;
begin
  if CurUninstallStep = usUninstall then begin
    for I := 0 to 5 do begin
      Ext := ExtensionAt(I);
      if RegValueExists(HKLM, MarkerKey, ComponentName(Ext)) then begin
        RemoveOwned(Ext, ProviderId(Ext));
        RemoveOwned('SystemFileAssociations\' + Ext, ProviderId(Ext));
      end;
    end;
  end;
end;
