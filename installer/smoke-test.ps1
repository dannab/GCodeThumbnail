$ErrorActionPreference = 'Stop'
$setup = (Resolve-Path 'setup-output/CNC-Thumbnails-Setup-0.2.0-x64.exe').Path
$dir = Join-Path $env:ProgramFiles 'GCodeThumbnail'
$handler = '{E357FCCD-A995-4576-B01F-234630154E96}'
$other = '{AAEEDEAD-5555-4444-9999-ABCD12345678}'
$ids = @{
    '.nc' = '{3AC188E0-5514-48C1-AB0A-5B5B820283D1}'
    '.tap' = '{3AC188E0-5514-48C1-AB0A-5B5B820283D1}'
    '.ngc' = '{3AC188E0-5514-48C1-AB0A-5B5B820283D1}'
    '.gcode' = '{3AC188E0-5514-48C1-AB0A-5B5B820283D1}'
    '.stl' = '{A2E38C41-324A-48BE-AF40-6E908211F101}'
    '.obj' = '{A2E38C42-324A-48BE-AF40-6E908211F102}'
}
$root = [Microsoft.Win32.Registry]::LocalMachine
$cr = [Microsoft.Win32.Registry]::ClassesRoot
function Get-Default($hive, $path) {
    $k = $hive.OpenSubKey($path)
    if ($k) { try { return $k.GetValue('') } finally { $k.Dispose() } }
}
function Read-Default($path) { Get-Default $root "Software\Classes\$path" }
function Write-Default($path,$value) {
    $k = $root.CreateSubKey("Software\Classes\$path")
    try { $k.SetValue('', $value) } finally { $k.Dispose() }
}
function Run-Setup($exe,$argsList) {
    $p = Start-Process -FilePath $exe -ArgumentList $argsList -Wait -PassThru
    if ($p.ExitCode -ne 0) { throw "$exe failed with exit code $($p.ExitCode)" }
}
function Has-Conflict($ext) {
    $paths = @("$ext\ShellEx\$handler", "SystemFileAssociations\$ext\ShellEx\$handler")
    $prog = Get-Default $cr $ext
    $choice = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey("Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\$ext\UserChoice")
    $userProg = $null
    if ($choice) { try { $userProg = $choice.GetValue('ProgId') } finally { $choice.Dispose() } }
    foreach ($id in @($prog,$userProg)) { if ($id) { $paths += "$id\ShellEx\$handler" } }
    foreach ($p in $paths) { $v = Get-Default $cr $p; if ($v -and $v -ne $ids[$ext]) { return $true } }
    return $false
}
$tap = ".tap\ShellEx\$handler"
$ngc = ".ngc\ShellEx\$handler"
if ((Read-Default $tap) -or (Read-Default $ngc)) { throw 'Unexpected pre-existing G-code test entries' }
Write-Default $tap $other
try {
    $expected = @{}
    $before = @{}
    foreach ($ext in $ids.Keys) {
        $expected[$ext] = -not (Has-Conflict $ext)
        foreach ($p in @("$ext\ShellEx\$handler","SystemFileAssociations\$ext\ShellEx\$handler")) { $before[$p] = Read-Default $p }
    }
    Run-Setup $setup @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/LANG=english','/TYPE=full')
    $dlls = @(
        @{ Name='GCodeThumbnail'; Id=$ids['.nc']; Test='gct-com-test' },
        @{ Name='STLThumbnail'; Id=$ids['.stl']; Test='STL-com-test' },
        @{ Name='OBJThumbnail'; Id=$ids['.obj']; Test='OBJ-com-test' }
    )
    foreach ($dll in $dlls) {
        $path = Join-Path $dir ($dll.Name + '.dll')
        if (-not (Test-Path $path)) { throw "DLL missing: $path" }
        if ((Read-Default "CLSID\$($dll.Id)\InprocServer32") -ne $path) { throw "COM registration missing: $path" }
        & "build/Release/$($dll.Test).exe" $path
        if ($LASTEXITCODE -ne 0) { throw "Installed COM bitmap test failed: $path" }
    }
    foreach ($ext in $ids.Keys) {
        foreach ($p in @("$ext\ShellEx\$handler","SystemFileAssociations\$ext\ShellEx\$handler")) {
            $want = if ($expected[$ext]) { $ids[$ext] } else { $before[$p] }
            if ((Read-Default $p) -ne $want) { throw "Unexpected association: $p" }
        }
        Write-Host "$ext : registered=$($expected[$ext])"
    }
    if ((Read-Default $tap) -ne $other) { throw 'Existing thumbnail handler was overwritten' }
    Write-Default $ngc $other
    Run-Setup "$dir\unins000.exe" @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART')
    foreach ($dll in $dlls) {
        if (Read-Default "CLSID\$($dll.Id)\InprocServer32") { throw "Orphaned CLSID: $($dll.Id)" }
        if (Test-Path (Join-Path $dir ($dll.Name + '.dll'))) { throw "Orphaned DLL: $($dll.Name)" }
    }
    foreach ($ext in $ids.Keys) {
        foreach ($p in @("$ext\ShellEx\$handler","SystemFileAssociations\$ext\ShellEx\$handler")) {
            $want = if ($p -eq $ngc) { $other } else { $before[$p] }
            if ((Read-Default $p) -ne $want) { throw "Uninstall did not preserve/restore: $p" }
        }
    }
    # Custom installation: only one DLL and its class should be installed.
    Run-Setup $setup @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/LANG=english','/TYPE=custom','/COMPONENTS=gcode')
    if (-not (Test-Path "$dir\GCodeThumbnail.dll")) { throw 'Custom G-code install failed' }
    foreach ($name in @('STLThumbnail','OBJThumbnail')) {
        if (Test-Path "$dir\$name.dll") { throw "Unselected component installed: $name" }
    }
    Run-Setup "$dir\unins000.exe" @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART')
    Write-Host 'Three-provider installer, conflict preservation, uninstall and component selection passed.'
} finally {
    foreach ($p in @($tap,$ngc)) {
        if ((Read-Default $p) -eq $other) {
            $k = $root.OpenSubKey("Software\Classes\$p",$true)
            try { $k.DeleteValue('', $false) } finally { $k.Dispose() }
        }
    }
}
