#Requires -RunAsAdministrator
param([string[]]$Extensions = @('.nc','.tap','.ngc','.gcode'))
$ErrorActionPreference = 'Stop'
if (-not [Environment]::Is64BitProcess -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') { throw 'Use 64-bit Windows PowerShell on x64 Windows.' }
$clsid = '{3AC188E0-5514-48C1-AB0A-5B5B820283D1}'
$handler = '{E357FCCD-A995-4576-B01F-234630154E96}'
$dll = Join-Path $PSScriptRoot 'GCodeThumbnail.dll'
if (-not (Test-Path -LiteralPath $dll)) { $dll = Join-Path $PSScriptRoot 'build\Release\GCodeThumbnail.dll' }
if (-not (Test-Path -LiteralPath $dll)) { throw 'DLL not found. Compile the project or use the Windows Actions artifact.' }
$root = [Microsoft.Win32.Registry]::LocalMachine
$cr = [Microsoft.Win32.Registry]::ClassesRoot
$cu = [Microsoft.Win32.Registry]::CurrentUser
function Get-Default($hive, [string]$path) {
    $k = $hive.OpenSubKey($path)
    if ($null -eq $k) { return $null }
    try { return $k.GetValue('') } finally { $k.Dispose() }
}
function Set-Default([string]$path, [string]$value) {
    $k = $root.CreateSubKey("SOFTWARE\Classes\$path")
    try { $k.SetValue('', $value, [Microsoft.Win32.RegistryValueKind]::String) } finally { $k.Dispose() }
}
$allowed = @('.nc','.tap','.ngc','.gcode')
$selected = @()
foreach ($ext in ($Extensions | Select-Object -Unique)) {
    if ($ext -notin $allowed) { throw "Unsupported extension: $ext" }
    $paths = @("$ext\ShellEx\$handler", "SystemFileAssociations\$ext\ShellEx\$handler")
    $prog = Get-Default $cr $ext
    $choice = $cu.OpenSubKey("Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\$ext\UserChoice")
    $userProg = $null
    if ($choice) { try { $userProg = $choice.GetValue('ProgId') } finally { $choice.Dispose() } }
    foreach ($id in @($prog,$userProg)) { if ($id) { $paths += "$id\ShellEx\$handler" } }
    $conflict = $false
    foreach ($path in $paths) { $old = Get-Default $cr $path; if ($old -and $old -ne $clsid) { $conflict = $true; Write-Warning "Skipping $ext : existing thumbnail provider at $path"; break } }
    if (-not $conflict) { $selected += $ext }
}
if ($selected.Count -eq 0) { throw 'No extensions available; no changes made.' }
$dest = Join-Path $env:ProgramFiles 'GCodeThumbnail'
$target = Join-Path $dest 'GCodeThumbnail.dll'
New-Item -ItemType Directory -Path $dest -Force | Out-Null
if ((Resolve-Path -LiteralPath $dll).Path -ne $target) { Copy-Item -LiteralPath $dll -Destination $target -Force }
Set-Default "CLSID\$clsid" 'GCodeThumbnail CNC preview'
Set-Default "CLSID\$clsid\InprocServer32" $target
$k = $root.OpenSubKey("SOFTWARE\Classes\CLSID\$clsid\InprocServer32", $true)
try { $k.SetValue('ThreadingModel','Apartment',[Microsoft.Win32.RegistryValueKind]::String) } finally { $k.Dispose() }
foreach ($ext in $selected) {
    Set-Default "$ext\ShellEx\$handler" $clsid
    Set-Default "SystemFileAssociations\$ext\ShellEx\$handler" $clsid
    Write-Host "Registered $ext"
}
Add-Type -TypeDefinition 'using System.Runtime.InteropServices; public static class GctShell { [DllImport("shell32.dll")] public static extern void SHChangeNotify(int e, uint f, System.IntPtr a, System.IntPtr b); }'
[GctShell]::SHChangeNotify(0x08000000,0,[IntPtr]::Zero,[IntPtr]::Zero)
Write-Host 'Done. Open Explorer in Large icons view. If needed, clear the thumbnail cache or sign out and back in.'
