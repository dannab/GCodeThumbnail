$ErrorActionPreference = 'Stop'
$setup = (Resolve-Path 'setup-output/GCodeThumbnail-Setup-0.1.0-x64.exe').Path
$dir = Join-Path $env:ProgramFiles 'GCodeThumbnail'
$clsid = '{3AC188E0-5514-48C1-AB0A-5B5B820283D1}'
$handler = '{E357FCCD-A995-4576-B01F-234630154E96}'
$other = '{AAEEDEAD-5555-4444-9999-ABCD12345678}'
$classes = [Microsoft.Win32.Registry]::LocalMachine
function Read-Default($path) {
    $k = $classes.OpenSubKey("Software\Classes\$path")
    if ($k) { try { return $k.GetValue('') } finally { $k.Dispose() } }
}
function Write-Default($path, $value) {
    $k = $classes.CreateSubKey("Software\Classes\$path")
    try { $k.SetValue('', $value) } finally { $k.Dispose() }
}
function Run-Setup($exe, $argsList) {
    $p = Start-Process -FilePath $exe -ArgumentList $argsList -Wait -PassThru
    if ($p.ExitCode -ne 0) { throw "$exe failed with exit code $($p.ExitCode)" }
}
$tap = ".tap\ShellEx\$handler"
$ngc = ".ngc\ShellEx\$handler"
if ((Read-Default $tap) -or (Read-Default $ngc)) { throw 'Unexpected pre-existing test registry entries' }
Write-Default $tap $other
try {
    Run-Setup $setup @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/LANG=english')
    if (-not (Test-Path "$dir\GCodeThumbnail.dll")) { throw 'DLL not installed' }
    if ((Read-Default "CLSID\$clsid\InprocServer32") -ne "$dir\GCodeThumbnail.dll") { throw 'COM registration missing' }
    if ((Read-Default $tap) -ne $other) { throw 'Existing thumbnail handler was overwritten' }
    foreach ($ext in @('.nc','.ngc','.gcode')) {
        foreach ($p in @("$ext\ShellEx\$handler","SystemFileAssociations\$ext\ShellEx\$handler")) {
            if ((Read-Default $p) -ne $clsid) { throw "Missing registration: $p" }
        }
    }
    & build/Release/gct-com-test.exe "$dir\GCodeThumbnail.dll"
    if ($LASTEXITCODE -ne 0) { throw 'Installed COM provider failed bitmap test' }
    # Simulate another application taking ownership after setup.
    Write-Default $ngc $other
    Run-Setup "$dir\unins000.exe" @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART')
    if ((Read-Default $tap) -ne $other -or (Read-Default $ngc) -ne $other) { throw 'Uninstall removed another provider' }
    if (Read-Default "CLSID\$clsid\InprocServer32") { throw 'COM class not unregistered' }
    foreach ($p in @(".nc\ShellEx\$handler",".gcode\ShellEx\$handler","SystemFileAssociations\.nc\ShellEx\$handler","SystemFileAssociations\.ngc\ShellEx\$handler","SystemFileAssociations\.gcode\ShellEx\$handler")) {
        if ((Read-Default $p) -eq $clsid) { throw "Orphaned registration: $p" }
    }
    if (Test-Path "$dir\GCodeThumbnail.dll") { throw 'DLL remains after uninstall' }
    Write-Host 'Installer and uninstaller smoke tests passed.'
} finally {
    foreach ($p in @($tap,$ngc)) {
        if ((Read-Default $p) -eq $other) {
            $k = $classes.OpenSubKey("Software\Classes\$p",$true)
            try { $k.DeleteValue('', $false) } finally { $k.Dispose() }
        }
    }
}
