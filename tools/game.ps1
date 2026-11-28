param([string]$proc = "ArmaReforgerSteamDiag", [string]$click = "", [string]$key = "")
# Screenshots a game window (screen copy, works for DirectX) and optionally clicks "x,y" (window-relative) or sends keys first.
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @"
using System; using System.Runtime.InteropServices;
public class G { [StructLayout(LayoutKind.Sequential)] public struct R { public int L,T,Ri,B; }
[StructLayout(LayoutKind.Sequential)] public struct PT { public int X,Y; }
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out R r);
[DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref PT p);
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
[DllImport("user32.dll")] public static extern void mouse_event(uint f, uint x, uint y, uint d, IntPtr e); }
"@
$p = Get-Process $proc | Where-Object { $_.MainWindowHandle -ne 0 } | Select-Object -First 1
$h = $p.MainWindowHandle
[G]::SetForegroundWindow($h) | Out-Null; Start-Sleep -Milliseconds 300
$c = New-Object G+R; [G]::GetClientRect($h, [ref]$c) | Out-Null
$o = New-Object G+PT; [G]::ClientToScreen($h, [ref]$o) | Out-Null
if ($click) { $xy = $click.Split(","); [G]::SetCursorPos($o.X + [int]$xy[0], $o.Y + [int]$xy[1]) | Out-Null; Start-Sleep -Milliseconds 150; [G]::mouse_event(2,0,0,0,[IntPtr]::Zero); Start-Sleep -Milliseconds 80; [G]::mouse_event(4,0,0,0,[IntPtr]::Zero); Start-Sleep -Milliseconds 1500 }
if ($key) { [System.Windows.Forms.SendKeys]::SendWait($key); Start-Sleep -Milliseconds 1500 }
$bmp = New-Object System.Drawing.Bitmap $c.Ri, $c.B
$g = [System.Drawing.Graphics]::FromImage($bmp); $g.CopyFromScreen($o.X, $o.Y, 0, 0, $bmp.Size)
$bmp.Save("$env:TEMP\claude\wb\game.png"); "client $($c.Ri)x$($c.B) at $($o.X),$($o.Y)"
