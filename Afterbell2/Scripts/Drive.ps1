<#
.SYNOPSIS
  Developers only: starts the packaged Development game the ordinary way, presses keys in its window, saves pictures of that window in Saved\Drive, and stops the game.
.PARAMETER Do
  Steps parted by semicolons: wait 3 | key Enter | hold W 2 | down W | up W | click 800 450 | look 300 0 | shot name. Places are pixels of the window.
  Names of keys are those of Windows Forms: W, Space, Enter, LShiftKey, LControlKey, D1.
#>
param([Parameter(Mandatory = $true)][string]$Do, [int]$Width = 1600, [int]$Height = 900, [int]$Hot = 78, [int]$Most = 300, [string]$More = '')
. (Join-Path $PSScriptRoot 'Common.ps1')
$place = Join-Path $Root 'Packaged\Development\Windows\Afterbell2'
$game = Join-Path $place 'Binaries\Win64\Afterbell2.exe'
if (-not (Test-Path $game)) { Stop-WithMessage 'There is no packaged Development game yet. Run Scripts\Package.ps1 first.' }
$out = Join-Path $Root 'Saved\Drive'; New-Item -ItemType Directory -Force $out | Out-Null
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class AbWin {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint f, UIntPtr e);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint c, uint t);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
'@
[AbWin]::SetProcessDPIAware() | Out-Null
$run = Start-Process -FilePath $game -ArgumentList "-windowed -ResX=$Width -ResY=$Height -nosplash $More" -PassThru
$clock = [Diagnostics.Stopwatch]::StartNew()
while (-not $run.HasExited -and $run.MainWindowHandle -eq 0 -and $clock.Elapsed.TotalSeconds -lt 60) { Start-Sleep -Milliseconds 500; $run.Refresh() }
$w = $run.MainWindowHandle
$held = @{}
# Keys go to whatever window is in front, so nothing is pressed unless that is the game.
function Test-Front { if ([AbWin]::GetForegroundWindow() -ne $w) { [AbWin]::SetForegroundWindow($w) | Out-Null; Start-Sleep -Milliseconds 60 } if ([AbWin]::GetForegroundWindow() -ne $w) { Write-Host 'the game is not in front: step left out'; return $false } return $true }
function Send-Key([string]$k, [bool]$press) { $v = [byte][int][Enum]::Parse([System.Windows.Forms.Keys], $k, $true); [AbWin]::keybd_event($v, [byte][AbWin]::MapVirtualKey($v, 0), $(if ($press) { 0 } else { 2 }), [UIntPtr]::Zero); if ($press) { $held[$k] = 1 } else { $held.Remove($k) } }
foreach ($step in $Do.Split(';')) {
    $p = @($step.Trim() -split '\s+'); if (-not $p[0]) { continue }
    if ($run.HasExited -or $clock.Elapsed.TotalSeconds -gt $Most) { Write-Host 'the game ended or time is up'; break }
    if ([int](& nvidia-smi --query-gpu=temperature.gpu --format=csv,noheader) -ge $Hot) { Write-Host 'too hot'; break }
    switch ($p[0]) {
        'wait' { Start-Sleep -Milliseconds ([int]([double]$p[1] * 1000)) }
        'key' { if (Test-Front) { Send-Key $p[1] $true; Start-Sleep -Milliseconds 90; Send-Key $p[1] $false } }
        'hold' { if (Test-Front) { Send-Key $p[1] $true; Start-Sleep -Milliseconds ([int]([double]$p[2] * 1000)); Send-Key $p[1] $false } }
        'down' { if (Test-Front) { Send-Key $p[1] $true } }
        'up' { Send-Key $p[1] $false }
        'look' { if (Test-Front) { for ($i = 0; $i -lt 20; ++$i) { [AbWin]::mouse_event(1, [int]($p[1] / 20), [int]($p[2] / 20), 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 15 } } }
        'click' {
            if (Test-Front) {
                # Always inside the window: a click must never land on something else.
                $q = New-Object AbWin+POINT; $q.X = [int]($Width / 2); $q.Y = [int]($Height / 2); if ($p.Count -gt 2) { $q.X = [int]$p[1]; $q.Y = [int]$p[2] }
                [AbWin]::ClientToScreen($w, [ref]$q) | Out-Null; [AbWin]::SetCursorPos($q.X, $q.Y) | Out-Null; Start-Sleep -Milliseconds 100
                [AbWin]::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 80; [AbWin]::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero)
            }
        }
        'shot' {
            $r = New-Object AbWin+RECT; [AbWin]::GetClientRect($w, [ref]$r) | Out-Null
            $b = New-Object System.Drawing.Bitmap $r.R, $r.B; $g = [System.Drawing.Graphics]::FromImage($b); $dc = $g.GetHdc()
            [AbWin]::PrintWindow($w, $dc, 3) | Out-Null; $g.ReleaseHdc($dc); $b.Save((Join-Path $out ($p[1] + '.jpg')), [System.Drawing.Imaging.ImageFormat]::Jpeg); $g.Dispose(); $b.Dispose()
        }
        default { Write-Host "unknown step: $step" }
    }
}
foreach ($k in @($held.Keys)) { Send-Key $k $false }
$heat = [int](& nvidia-smi --query-gpu=temperature.gpu --format=csv,noheader)
if (-not $run.HasExited) { Stop-Process -Id $run.Id -Force }
Select-String -Path (Join-Path $place 'Saved\Logs\Afterbell2.log') -Pattern 'LogAfterbell: (Error|Warning)|Fatal|Ensure' | Select-Object -Last 12 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(260, $_.Line.Length)) }
Write-Host ("done after {0:n0} s, graphics card {1} C" -f $clock.Elapsed.TotalSeconds, $heat)
