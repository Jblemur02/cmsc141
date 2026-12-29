<#
.SYNOPSIS
  Remakes only some of the assets, for quick changes. Setup.ps1 has to have run once.
.PARAMETER Steps
  Any of: tables looks textures materials kit figures people sky land far sounds map. Add rebuild-map to place every world square again.
#>
param([Parameter(Mandatory = $true)][string]$Steps, [string]$EngineRoot)
. (Join-Path $PSScriptRoot 'Common.ps1')
$ue = Get-Engine $EngineRoot
$note = Join-Path $Root 'Saved\AfterbellSetup.txt'
if (Test-Path $note) { Remove-Item $note }
$script = (Join-Path $Root 'Content\Python\afterbell_setup.py').Replace('\', '/')
$env:AFTERBELL_SETUP = "quit $Steps"
$clock = [Diagnostics.Stopwatch]::StartNew()
Start-Process -FilePath $ue.Editor -ArgumentList "`"$Project`" -ExecutePythonScript=`"$script`" -unattended -nosplash -nopause" -Wait -WindowStyle Hidden
$env:AFTERBELL_SETUP = $null
$log = Join-Path $Root 'Saved\Logs\Afterbell2.log'
# A material that is being rebuilt complains until its last wire is in place, so those lines say nothing.
Select-String -Path $log -Pattern 'Afterbell: |Afterbell setup|LogPython: Error|LogMaterial: .*[Ee]rror|error X|: Error: ' | Select-Object -Last 60 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(300, $_.Line.Length)) }
$result = if (Test-Path $note) { (Get-Content $note -Raw).Trim() } else { 'no note' }
Write-Host ("{0} after {1:n0} s" -f $result, $clock.Elapsed.TotalSeconds)
