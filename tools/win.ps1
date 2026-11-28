param([string]$close = "", [string]$shot = "")
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public class WW { public delegate bool P(IntPtr h, IntPtr l);
[StructLayout(LayoutKind.Sequential)] public struct R { public int L,T,Ri,B; }
[DllImport("user32.dll")] public static extern bool EnumWindows(P p, IntPtr l);
[DllImport("user32.dll")] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
[DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
public static List<string> L(uint pid){ var r=new List<string>(); EnumWindows((h,l)=>{ uint p; GetWindowThreadProcessId(h,out p); if(p==pid && IsWindowVisible(h)){ var s=new StringBuilder(512); GetWindowText(h,s,512); r.Add(h.ToString()+" | "+s);} return true;},IntPtr.Zero); return r; } }
"@
$wb = Get-Process | Where-Object { $_.ProcessName -like '*ArmaReforgerWorkbench*' }
[WW]::L([uint32]$wb.Id)
if ($shot) { $h=[IntPtr][int64]$shot; $r=New-Object WW+R; [WW]::GetWindowRect($h,[ref]$r)|Out-Null; $bmp=New-Object System.Drawing.Bitmap ($r.Ri-$r.L),($r.B-$r.T); $g=[System.Drawing.Graphics]::FromImage($bmp); $dc=$g.GetHdc(); [WW]::PrintWindow($h,$dc,2)|Out-Null; $g.ReleaseHdc($dc); $bmp.Save("$env:TEMP\claude\wb\shot.png"); "shot saved" }
if ($close) { [WW]::PostMessage([IntPtr][int64]$close,0x10,[IntPtr]::Zero,[IntPtr]::Zero) }
