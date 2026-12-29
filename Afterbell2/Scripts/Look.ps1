<#
.SYNOPSIS
  Developers only: starts the game, stands the hero at each place listed in a file, saves a picture of each in Saved\Tour, and quits.
  Watches the graphics card and stops the game if it gets hot or takes too long.
.PARAMETER Views
  A file with one place per line: name, metres north, metres east, yaw, pitch, and optionally the words fight, run, front (seen from the front), close (a long lens), horse,
  ride, bolt, dial, watch, turn=degrees, for=seconds and fov=degrees.
.PARAMETER Packaged
  Runs the packaged Development game instead of the project. Its pictures and log are in Packaged\Development\Windows\Afterbell2\Saved.
#>
param([string]$Views, [int]$Seconds = 500, [int]$Hot = 78, [int]$Width = 1600, [int]$Height = 900, [string]$EngineRoot, [string]$More = '', [switch]$Packaged)
. (Join-Path $PSScriptRoot 'Common.ps1')
$place = $Root; $first = "`"$Project`" -game "
if ($Packaged) {
    # The program beside the folders only starts this one. Starting it directly means there is one program to watch and to stop.
    $place = Join-Path $Root 'Packaged\Development\Windows\Afterbell2'; $first = ''
    $game = Join-Path $place 'Binaries\Win64\Afterbell2.exe'
    if (-not (Test-Path $game)) { Stop-WithMessage 'There is no packaged Development game yet. Run Scripts\Package.ps1 first.' }
}
else { $game = Join-Path (Split-Path (Get-Engine $EngineRoot).Editor) 'UnrealEditor.exe' }
$list = if ($Views) { " -AfterbellViews=`"$((Resolve-Path $Views).Path)`"" } else { '' }
$clock = [Diagnostics.Stopwatch]::StartNew()
$run = Start-Process -FilePath $game -ArgumentList "$first-windowed -ResX=$Width -ResY=$Height -AfterbellTour$list -unattended -nosplash $More" -PassThru
$top = 0; $why = 'finished'
while (-not $run.HasExited) {
    Start-Sleep -Seconds 4
    $heat = [int](& nvidia-smi --query-gpu=temperature.gpu --format=csv,noheader)
    if ($heat -gt $top) { $top = $heat }
    if ($heat -ge $Hot) { $why = "stopped: the graphics card reached $heat C"; Stop-Process -Id $run.Id -Force; break }
    if ($clock.Elapsed.TotalSeconds -gt $Seconds) { $why = 'stopped: out of time'; Stop-Process -Id $run.Id -Force; break }
}
$log = Join-Path $place 'Saved\Logs\Afterbell2.log'
Select-String -Path $log -Pattern 'Tour: |LogAfterbell: (Error|Warning)|Fatal|Ensure|error X|Failed to compile' | Select-Object -Last 45 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(260, $_.Line.Length)) }
Write-Host ("{0} after {1:n0} s, graphics card at most {2} C" -f $why, $clock.Elapsed.TotalSeconds, $top)
