Add-Type -TypeDefinition @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class CG {
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
    delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc f, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    public static IntPtr GameWindow(uint pid) {
        IntPtr found = IntPtr.Zero;
        EnumWindows((h, l) => {
            uint p; GetWindowThreadProcessId(h, out p);
            if (p != pid || !IsWindowVisible(h)) return true;
            var sb = new StringBuilder(256); GetWindowText(h, sb, 256); string t = sb.ToString();
            if (t.Length == 0 || t.StartsWith("OpenXR Simulator")) return true;
            found = h; return false;
        }, IntPtr.Zero);
        return found;
    }
}
'@
$p = Get-Process SHProto-Win64-Shipping -ErrorAction SilentlyContinue
if (-not $p) { "game was not running"; exit 0 }
[void][CG]::PostMessage([CG]::GameWindow([uint32]$p.Id), 0x0010, [IntPtr]0, [IntPtr]0)
for ($i = 0; $i -lt 40; $i++) { Start-Sleep 1; if (-not (Get-Process SHProto-Win64-Shipping -ErrorAction SilentlyContinue)) { "game closed by its own quit"; exit 0 } }
"GAME STILL RUNNING after 40 s"
