#Requires -RunAsAdministrator
$ErrorActionPreference = 'Stop'
if (-not [Environment]::Is64BitProcess) { throw 'Use 64-bit Windows PowerShell.' }
$clsid = '{3AC188E0-5514-48C1-AB0A-5B5B820283D1}'
$handler = '{E357FCCD-A995-4576-B01F-234630154E96}'
$root = [Microsoft.Win32.Registry]::LocalMachine
foreach ($ext in @('.nc','.tap','.ngc','.gcode')) {
    foreach ($p in @("$ext\ShellEx\$handler", "SystemFileAssociations\$ext\ShellEx\$handler")) {
        $k = $root.OpenSubKey("SOFTWARE\Classes\$p", $true)
        if ($k) { try { if ($k.GetValue('') -eq $clsid) { $k.DeleteValue('', $false) } } finally { $k.Dispose() } }
        $k = $root.OpenSubKey("SOFTWARE\Classes\$p")
        if ($k) { $empty = ($k.ValueCount -eq 0 -and $k.SubKeyCount -eq 0); $k.Dispose(); if ($empty) { $root.DeleteSubKey("SOFTWARE\Classes\$p",$false) } }
    }
}
$root.DeleteSubKeyTree("SOFTWARE\Classes\CLSID\$clsid",$false)
Add-Type -TypeDefinition 'using System.Runtime.InteropServices; public static class GctShell { [DllImport("shell32.dll")] public static extern void SHChangeNotify(int e, uint f, System.IntPtr a, System.IntPtr b); }'
[GctShell]::SHChangeNotify(0x08000000,0,[IntPtr]::Zero,[IntPtr]::Zero)
$target = Join-Path $env:ProgramFiles 'GCodeThumbnail\GCodeThumbnail.dll'
try { if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target -Force } } catch { Write-Warning 'DLL still in use. Reboot, then delete GCodeThumbnail.dll from Program Files\GCodeThumbnail.' }
Write-Host 'Unregistered. Existing cached thumbnails may remain until the cache is cleared.'
