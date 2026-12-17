#define AppName "GCodeThumbnail"
#define AppVersion "0.1.0"
#define ProviderCLSID "{3AC188E0-5514-48C1-AB0A-5B5B820283D1}"
#define ThumbnailHandler "{E357FCCD-A995-4576-B01F-234630154E96}"

[Setup]
AppId={{E07E4760-1E82-4C6C-A2E5-4A049AF9E578}
AppName={#AppName}
AppVersion={#AppVersion}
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
OutputBaseFilename=GCodeThumbnail-Setup-0.1.0-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=GCodeThumbnail
UninstallDisplayIcon={app}\unins000.exe
SetupLogging=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"

[Files]
Source: "..\build\Release\GCodeThumbnail.dll"; DestDir: "{app}"; Flags: ignoreversion restartreplace uninsrestartdelete
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion

[Registry]
Root: HKLM; Subkey: "Software\Classes\CLSID\{#ProviderCLSID}"; ValueType: string; ValueData: "GCodeThumbnail CNC preview"; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\CLSID\{#ProviderCLSID}\InprocServer32"; ValueType: string; ValueData: "{app}\GCodeThumbnail.dll"
Root: HKLM; Subkey: "Software\Classes\CLSID\{#ProviderCLSID}\InprocServer32"; ValueType: string; ValueName: "ThreadingModel"; ValueData: "Apartment"
Root: HKLM; Subkey: "Software\Classes\.nc\ShellEx\{#ThumbnailHandler}"; ValueType: string; ValueData: "{#ProviderCLSID}"; Check: CanRegister('.nc')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.nc\ShellEx\{#ThumbnailHandler}"; ValueType: string; ValueData: "{#ProviderCLSID}"; Check: CanRegister('.nc')
Root: HKLM; Subkey: "Software\Classes\.tap\ShellEx\{#ThumbnailHandler}"; ValueType: string; ValueData: "{#ProviderCLSID}"; Check: CanRegister('.tap')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.tap\ShellEx\{#ThumbnailHandler}"; ValueType: string; ValueData: "{#ProviderCLSID}"; Check: CanRegister('.tap')
Root: HKLM; Subkey: "Software\Classes\.ngc\ShellEx\{#ThumbnailHandler}"; ValueType: string; ValueData: "{#ProviderCLSID}"; Check: CanRegister('.ngc')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.ngc\ShellEx\{#ThumbnailHandler}"; ValueType: string; ValueData: "{#ProviderCLSID}"; Check: CanRegister('.ngc')
Root: HKLM; Subkey: "Software\Classes\.gcode\ShellEx\{#ThumbnailHandler}"; ValueType: string; ValueData: "{#ProviderCLSID}"; Check: CanRegister('.gcode')
Root: HKLM; Subkey: "Software\Classes\SystemFileAssociations\.gcode\ShellEx\{#ThumbnailHandler}"; ValueType: string; ValueData: "{#ProviderCLSID}"; Check: CanRegister('.gcode')

[Code]
const
  ProviderId = '{#ProviderCLSID}';
  HandlerId = '{#ThumbnailHandler}';

function HandlerPath(Key: String): String;
begin
  Result := Key + '\ShellEx\' + HandlerId;
end;

function Conflicting(Key: String): Boolean;
var V: String;
begin
  Result := RegQueryStringValue(HKCR, HandlerPath(Key), '', V) and
    (V <> '') and (CompareText(V, ProviderId) <> 0);
end;

function CanRegister(Ext: String): Boolean;
var Prog: String;
begin
  Result := False;
  if Conflicting(Ext) or Conflicting('SystemFileAssociations\' + Ext) then Exit;
  if RegQueryStringValue(HKCR, Ext, '', Prog) then
    if (Prog <> '') and Conflicting(Prog) then Exit;
  if RegQueryStringValue(HKCU,
    'Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\' + Ext + '\UserChoice',
    'ProgId', Prog) then
    if (Prog <> '') and Conflicting(Prog) then Exit;
  Result := True;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var I, Count: Integer; Skipped, Ext: String;
begin
  Result := '';
  Count := 0;
  Skipped := '';
  for I := 0 to 3 do begin
    case I of
      0: Ext := '.nc';
      1: Ext := '.tap';
      2: Ext := '.ngc';
      3: Ext := '.gcode';
    end;
    if CanRegister(Ext) then Count := Count + 1
    else Skipped := Skipped + ' ' + Ext;
  end;
  if Count = 0 then begin
    if ActiveLanguage = 'italian' then
      Result := 'Tutte le estensioni hanno gia un gestore di miniature. Nessuna modifica effettuata.'
    else Result := 'All extensions already have a different thumbnail provider. No changes made.';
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

procedure RemoveOwned(Key: String);
var P, V: String;
begin
  P := 'Software\Classes\' + HandlerPath(Key);
  if RegQueryStringValue(HKLM, P, '', V) then begin
    if CompareText(V, ProviderId) = 0 then begin
      RegDeleteValue(HKLM, P, '');
      RegDeleteKeyIfEmpty(HKLM, P);
    end;
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var I: Integer; Ext: String;
begin
  if CurUninstallStep = usUninstall then begin
    for I := 0 to 3 do begin
      case I of
        0: Ext := '.nc';
        1: Ext := '.tap';
        2: Ext := '.ngc';
        3: Ext := '.gcode';
      end;
      RemoveOwned(Ext);
      RemoveOwned('SystemFileAssociations\' + Ext);
    end;
  end;
end;
