<#
.SYNOPSIS
  Stops the game and the signalling server that StartBrowserPlay.ps1 started. Nothing else is touched.
#>
. (Join-Path $PSScriptRoot 'Common.ps1')

$state = Join-Path $Root 'Saved\BrowserPlay.json'
if (-not (Test-Path $state)) { Write-Host 'Browser play is not running.'; return }
$ids = Get-Content $state -Raw | ConvertFrom-Json
# Windows reuses process numbers. Anything that began after the note was written is somebody else's.
$written = (Get-Item $state).LastWriteTime.AddSeconds(5)
function Test-Ours([int]$Id) {
    if ($Id -le 0) { return $false }
    $p = Get-Process -Id $Id -ErrorAction SilentlyContinue
    return $null -ne $p -and $p.StartTime -le $written
}
function Stop-Tree([int]$Id) {
    Get-CimInstance Win32_Process -Filter "ParentProcessId=$Id" | ForEach-Object { Stop-Tree $_.ProcessId }
    Stop-Process -Id $Id -Force -ErrorAction SilentlyContinue
}
# The game is asked to close first. Drawing off screen, it may have no window to ask, and is then ended after 8 seconds.
if (Test-Ours $ids.Game) {
    $game = Get-Process -Id $ids.Game
    $null = & cmd /c "taskkill /PID $($ids.Game) /T >NUL 2>&1"
    $null = $game.WaitForExit(8000)
    if (-not $game.HasExited) { Stop-Tree $ids.Game }
}
if (Test-Ours $ids.Signalling) { Stop-Tree $ids.Signalling }
Remove-Item $state
Remove-Item (Join-Path $Root 'Saved\BrowserPlay.token') -ErrorAction SilentlyContinue
Write-Host 'Stopped. Anything played since the last save may be lost, so use Pause > Save now before you stop.'
