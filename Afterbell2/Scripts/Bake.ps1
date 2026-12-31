<#
.SYNOPSIS
  Remakes only some of the assets, for quick changes. Setup.ps1 has to have run once.
.PARAMETER Steps
  Any of: tables looks textures materials kit figures people sky land far sounds map. Add rebuild-map to place every world square again.
  The table assets keep the values they were given in the editor. Say fresh-tables instead of tables to take every number from the code again: the old ones move to Saved\OldTables.
#>
param([Parameter(Mandatory = $true)][string]$Steps, [string]$EngineRoot)
. (Join-Path $PSScriptRoot 'Common.ps1')
$ue = Get-Engine $EngineRoot
$note = Join-Path $Root 'Saved\AfterbellSetup.txt'
if (Test-Path $note) { Remove-Item $note }
if ($Steps -match 'fresh-tables') {
    $data = Join-Path $Root 'Content\Afterbell\Data'
    $old = Join-Path $Root ('Saved\OldTables\' + (Get-Date -Format 'yyyy-MM-dd-HHmmss'))
    New-Item -ItemType Directory -Force $old | Out-Null
    foreach ($name in 'Weapons', 'Foes', 'Bosses', 'Attacks', 'DA_Encounters.uasset', 'DA_Tuning.uasset') { if (Test-Path (Join-Path $data $name)) { Move-Item (Join-Path $data $name) $old } }
    $Steps = $Steps.Replace('fresh-tables', 'tables')
}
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
