<#
.SYNOPSIS
  Compiles the editor and makes every asset and the map. Run this once after cloning, and again after changing the rules' models, land or sounds.
.PARAMETER EngineRoot
  Folder of Unreal Engine, for example "C:\Program Files\Epic Games\UE_5.8". Found automatically when left out.
.PARAMETER RebuildMap
  Places every world square again. Actors that you placed by hand stay.
.PARAMETER SkipHlod
  Leaves out the distant stand-ins. Quicker, but far buildings pop in.
#>
param([string]$EngineRoot, [switch]$RebuildMap, [switch]$SkipHlod)
. (Join-Path $PSScriptRoot 'Common.ps1')

$ue = Get-Engine $EngineRoot
$compiler = Get-Compiler
Write-Host "Unreal Engine $($ue.Version)`n$($ue.Root)"
if (-not $compiler) { Stop-WithMessage 'No C++ compiler was found. In the Visual Studio Installer, add the workload "Game development with C++".' }
Write-Host $compiler
$warning = Test-Toolset $ue
if ($warning) { Write-Warning $warning }

Invoke-Step 'Compile the editor' $ue.Build "Afterbell2Editor Win64 Development -Project=`"$Project`" -WaitMutex"

$note = Join-Path $Root 'Saved\AfterbellSetup.txt'
if (Test-Path $note) { Remove-Item $note }
$script = (Join-Path $Root 'Content\Python\afterbell_setup.py').Replace('\', '/')
$env:AFTERBELL_SETUP = if ($RebuildMap) { 'quit rebuild-map' } else { 'quit' }
Write-Host '== Make the assets and the map. The first run also compiles shaders and can take a long time.' -ForegroundColor Cyan
Write-Host '   If an editor window opens, leave it alone. It closes by itself.'
$code = Invoke-Program $ue.Editor "`"$Project`" -ExecutePythonScript=`"$script`" -unattended -nosplash -nopause -stdout"
$env:AFTERBELL_SETUP = $null
if (-not (Test-Path $note) -or (Get-Content $note -Raw).Trim() -ne 'ok') {
    Stop-WithMessage "The asset step did not finish (code $code). Search Saved\Logs\Afterbell2.log for `"Afterbell setup`"."
}
if (-not $SkipHlod) {
    Write-Host '== Build distant stand-ins' -ForegroundColor Cyan
    $code = Invoke-Program $ue.Editor "`"$Project`" /Game/Afterbell/Maps/Afterbell -run=WorldPartitionBuilderCommandlet -Builder=WorldPartitionHLODsBuilder -AllowCommandletRendering -unattended -nosplash -stdout"
    if ($code -ne 0) { Write-Warning "The distant stand-ins ended with code $code. The game works without them, but far buildings may pop in. The lines above say why." }
}
Write-BuildRecord $ue 'Setup'
Write-Host 'Ready. Open Afterbell2.uproject and press Play, or run Scripts\Package.ps1.' -ForegroundColor Green
