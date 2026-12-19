[Setup]
AppId={{E07E4760-1E82-4C6C-A2E5-4A049AF9E578}
AppName=CNC Thumbnails
AppVersion=0.2.1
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
OutputBaseFilename=CNC-Thumbnails-Base-Angle-Test-0.2.1-x64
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
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C41-324A-48BE-AF40-6E908211F101}"; ValueType: string; ValueData: "STLThumbnail"; Components: stl; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C41-324A-48BE-AF40-6E908211F101}\InprocServer32"; ValueType: string; ValueData: "{app}\STLThumbnail.dll"; Components: stl
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C41-324A-48BE-AF40-6E908211F101}\InprocServer32"; ValueType: string; ValueName: "ThreadingModel"; ValueData: "Apartment"; Components: stl
Root: HKLM; Subkey: "Software\GCodeThumbnail\Installer"; ValueType: string; ValueName: "stl"; ValueData: "1"; Components: stl; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C42-324A-48BE-AF40-6E908211F102}"; ValueType: string; ValueData: "OBJThumbnail"; Components: obj; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C42-324A-48BE-AF40-6E908211F102}\InprocServer32"; ValueType: string; ValueData: "{app}\OBJThumbnail.dll"; Components: obj
Root: HKLM; Subkey: "Software\Classes\CLSID\{{A2E38C42-324A-48BE-AF40-6E908211F102}\InprocServer32"; ValueType: string; ValueName: "ThreadingModel"; ValueData: "Apartment"; Components: obj
Root: HKLM; Subkey: "Software\GCodeThumbnail\Installer"; ValueType: string; ValueName: "obj"; ValueData: "1"; Components: obj; Flags: uninsdeletevalue uninsdeletekeyifempty

[Code]
const
  GCodeId = '{3AC188E0-5514-48C1-AB0A-5B5B820283D1}';
  StlId = '{A2E38C41-324A-48BE-AF40-6E908211F101}';
  ObjId = '{A2E38C42-324A-48BE-AF40-6E908211F102}';
  HandlerId = '{E357FCCD-A995-4576-B01F-234630154E96}';
  MarkerKey = 'Software\GCodeThumbnail\Installer';

  BackupKey = 'Software\GCodeThumbnail\ThumbnailBackup';
  ClassesKey = 'Software\Classes\';
  FileExts = 'Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts';

var
  Allowed: array[0..5] of Boolean;
  Forced: array[0..5] of Boolean;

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

// Backups are stored in the same hive as the modified value. Never change
// opening associations, UserChoice, third-party CLSIDs, or other ShellEx handlers.
function OtherHandler(Key, Id: String): Boolean;
var V: String; P: String;
begin
  P := ClassesKey + HandlerPath(Key);
  Result := False;
  if RegValueExists(HKLM, P, '') then begin
    if not RegQueryStringValue(HKLM, P, '', V) then begin Result := True; Exit; end;
    if (V <> '') and (CompareText(V, Id) <> 0) then begin Result := True; Exit; end;
  end;
  if RegValueExists(HKCU, P, '') then begin
    if not RegQueryStringValue(HKCU, P, '', V) then begin Result := True; Exit; end;
    if (V <> '') and (CompareText(V, Id) <> 0) then begin Result := True; Exit; end;
  end;
end;

function DefaultProg(Ext: String): String;
begin
  Result := '';
  RegQueryStringValue(HKCR, Ext, '', Result);
end;

function UserProg(Ext: String): String;
begin
  Result := '';
  RegQueryStringValue(HKCU, FileExts + '\' + Ext + '\UserChoice', 'ProgId', Result);
end;

// Never replace a ProgID thumbnail handler shared by another file extension.
// The extension-specific values can safely be replaced without affecting other formats.
function SharedProg(Prog, Ext: String): Boolean;
var Names: TArrayOfString; I: Integer; K: String;
begin
  Result := True;
  if not RegGetSubkeyNames(HKCR, '', Names) then Exit;
  for I := 0 to GetArrayLength(Names)-1 do begin
    K := Names[I];
    if (Copy(K,1,1) = '.') and (CompareText(K,Ext) <> 0) then
      if CompareText(DefaultProg(K),Prog) = 0 then Exit;
  end;
  if RegKeyExists(HKCU, FileExts) then begin
    if not RegGetSubkeyNames(HKCU, FileExts, Names) then Exit;
    for I := 0 to GetArrayLength(Names)-1 do begin
      K := Names[I];
      if (CompareText(K,Ext) <> 0) and (CompareText(UserProg(K),Prog) = 0) then Exit;
    end;
  end;
  Result := False;
end;

function HasConflict(Ext: String): Boolean;
var Id, P: String;
begin
  Id := ProviderId(Ext);
  Result := True;
  if OtherHandler(Ext,Id) or OtherHandler('SystemFileAssociations\' + Ext,Id) then Exit;
  P := DefaultProg(Ext);
  if (P <> '') and OtherHandler(P,Id) then Exit;
  P := UserProg(Ext);
  if (P <> '') and OtherHandler(P,Id) then Exit;
  Result := False;
end;

function CanForce(Ext: String): Boolean;
var P, Id: String;
begin
  Result := False;
  Id := ProviderId(Ext);
  P := DefaultProg(Ext);
  if (P <> '') and OtherHandler(P,Id) then
    if SharedProg(P,Ext) then Exit;
  P := UserProg(Ext);
  if (P <> '') and OtherHandler(P,Id) then
    if SharedProg(P,Ext) then Exit;
  Result := True;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var I, Count: Integer; Ext, Msg, Skipped: String; ForceSilent: Boolean;
begin
  Result := '';
  Count := 0;
  Skipped := '';
  ForceSilent := ExpandConstant('{param:FORCETHUMBNAILS|0}') = '1';
  for I := 0 to 5 do begin
    Allowed[I] := False;
    Forced[I] := False;
    Ext := ExtensionAt(I);
    if WizardIsComponentSelected(ComponentName(Ext)) then begin
      if not HasConflict(Ext) then Allowed[I] := True
      else if CanForce(Ext) then begin
        if WizardSilent then Forced[I] := ForceSilent
        else begin
          if ActiveLanguage = 'italian' then
            Msg := 'Esiste gia un gestore di miniature per ' + Ext + '.' + #13#10 +
              'Vuoi sostituirlo con CNC Thumbnails? Il gestore precedente verra ripristinato alla disinstallazione.'
          else
            Msg := 'A thumbnail provider is already registered for ' + Ext + '.' + #13#10 +
              'Replace it with CNC Thumbnails? The previous provider will be restored on uninstall.';
          Forced[I] := MsgBox(Msg, mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES;
        end;
        Allowed[I] := Forced[I];
      end;
      if Allowed[I] then Count := Count + 1
      else begin
        Skipped := Skipped + ' ' + Ext;
        Log('Skipping conflicting extension ' + Ext + ' (declined or shared ProgID)');
      end;
    end;
  end;
  if Count = 0 then begin
    if ActiveLanguage = 'italian' then
      Result := 'Nessuna estensione disponibile. Selezionare un altro componente o autorizzare la sostituzione.'
    else Result := 'No available extensions. Select another component or approve replacement.';
    Exit;
  end;
  if (Skipped <> '') and (not WizardSilent) then begin
    if ActiveLanguage = 'italian' then
      Msg := 'Gestori esistenti conservati per:' + Skipped + #13#10 +
        'Un gestore condiviso con altri formati non viene sostituito automaticamente.'
    else Msg := 'Existing handlers preserved for:' + Skipped + #13#10 +
      'A handler shared by multiple file formats is not replaced automatically.';
    MsgBox(Msg,mbInformation,MB_OK);
  end;
end;

function BackupPath(P: String): String;
begin
  // Registry key names may contain | but not a backslash; make a flat journal.
  Result := P;
  StringChangeEx(Result, '\', '|', True);
  Result := BackupKey + '\' + Result;
end;

procedure SetHandler(Root: Integer; Key, Id: String; Force: Boolean);
var P, B, Old: String; Had: Boolean;
begin
  P := ClassesKey + HandlerPath(Key);
  Had := RegValueExists(Root, P, '');
  Old := '';
  if Had then begin
    if not RegQueryStringValue(Root,P,'',Old) then
      RaiseException('Unsupported thumbnail registry value at ' + P);
    if CompareText(Old,Id) = 0 then Exit;
    if (Old <> '') and (not Force) then
      RaiseException('Thumbnail association changed during setup: ' + P);
  end;
  B := BackupPath(P);
  // Persist the original value before changing it. On a repair with our
  // handler already in place the early exit preserves the original backup.
  if not RegWriteStringValue(Root,B,'Path',P) then RaiseException('Cannot save thumbnail backup');
  if not RegWriteStringValue(Root,B,'Owner',Id) then RaiseException('Cannot save thumbnail backup');
  if Had then begin
    if not RegWriteStringValue(Root,B,'Original',Old) then RaiseException('Cannot save thumbnail backup');
    if not RegWriteStringValue(Root,B,'HadValue','1') then RaiseException('Cannot save thumbnail backup');
  end else begin
    if not RegWriteStringValue(Root,B,'HadValue','0') then RaiseException('Cannot save thumbnail backup');
  end;
  if not RegWriteStringValue(Root,P,'',Id) then RaiseException('Cannot register thumbnail handler: ' + P);
end;

procedure SetPair(Key, Id: String; Force, ExistingOnly: Boolean);
var P: String;
begin
  P := ClassesKey + HandlerPath(Key);
  if (not ExistingOnly) or RegValueExists(HKLM,P,'') then SetHandler(HKLM,Key,Id,Force);
  // Do not create a per-user override unless there already is one.
  if RegValueExists(HKCU,P,'') then SetHandler(HKCU,Key,Id,Force);
end;

procedure RegisterExtension(Ext: String; Force: Boolean);
var Id, P, Q: String;
begin
  Id := ProviderId(Ext);
  if Force then begin
    if not CanForce(Ext) then RaiseException('Shared thumbnail handler changed during setup: ' + Ext);
  end else if HasConflict(Ext) then RaiseException('Thumbnail association changed during setup: ' + Ext);
  SetPair(Ext,Id,Force,False);
  SetPair('SystemFileAssociations\' + Ext,Id,Force,False);
  if Force then begin
    P := DefaultProg(Ext);
    Q := UserProg(Ext);
    if (P <> '') and OtherHandler(P,Id) then SetPair(P,Id,True,True);
    if (Q <> '') and (CompareText(P,Q) <> 0) and OtherHandler(Q,Id) then SetPair(Q,Id,True,True);
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var I: Integer;
begin
  if CurStep = ssPostInstall then
    for I := 0 to 5 do
      if Allowed[I] then RegisterExtension(ExtensionAt(I),Forced[I]);
end;

procedure RestoreJournal(Root: Integer);
var Names: TArrayOfString; I: Integer; B,P,Id,Had,Old,Current: String; Ok: Boolean;
begin
  if not RegGetSubkeyNames(Root,BackupKey,Names) then Exit;
  for I := 0 to GetArrayLength(Names)-1 do begin
    B := BackupKey + '\' + Names[I];
    if RegQueryStringValue(Root,B,'Path',P) and
       RegQueryStringValue(Root,B,'Owner',Id) and
       RegQueryStringValue(Root,B,'HadValue',Had) then begin
      // Only restore while we still own the value. Never overwrite a later app.
      Ok := True;
      if RegQueryStringValue(Root,P,'',Current) then
        if CompareText(Current,Id) = 0 then begin
          if Had = '1' then begin
            Ok := RegQueryStringValue(Root,B,'Original',Old);
            if Ok then Ok := RegWriteStringValue(Root,P,'',Old);
          end else begin
            Ok := RegDeleteValue(Root,P,'');
            if Ok then RegDeleteKeyIfEmpty(Root,P);
          end;
        end;
      if Ok then RegDeleteKeyIncludingSubkeys(Root,B)
      else Log('Could not restore thumbnail backup: ' + P);
    end;
  end;
  RegDeleteKeyIfEmpty(Root,BackupKey);
end;

procedure RemoveOwned(Key, Id: String);
var P, V: String;
begin
  // Legacy 0.2.0 and manual installations had no journal.
  P := ClassesKey + HandlerPath(Key);
  if RegQueryStringValue(HKLM,P,'',V) then
    if CompareText(V,Id) = 0 then begin
      RegDeleteValue(HKLM,P,'');
      RegDeleteKeyIfEmpty(HKLM,P);
    end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var I: Integer; Ext: String;
begin
  if CurUninstallStep = usUninstall then begin
    RestoreJournal(HKLM);
    RestoreJournal(HKCU);
    for I := 0 to 5 do begin
      Ext := ExtensionAt(I);
      if RegValueExists(HKLM,MarkerKey,ComponentName(Ext)) then begin
        RemoveOwned(Ext,ProviderId(Ext));
        RemoveOwned('SystemFileAssociations\' + Ext,ProviderId(Ext));
      end;
    end;
  end;
end;
