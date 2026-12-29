<#
.SYNOPSIS
  Builds, cooks and packages the standalone Windows game into Packaged\<Configuration>.
.EXAMPLE
  .\Scripts\Package.ps1                              # Development, for testing
  .\Scripts\Package.ps1 -Configuration Shipping      # the version to give to players
#>
param([ValidateSet('Development', 'Shipping')][string]$Configuration = 'Development', [string]$EngineRoot)
. (Join-Path $PSScriptRoot 'Common.ps1')

if (-not (Test-Path (Join-Path $Root 'Content\Afterbell\Maps\Afterbell.umap'))) { Stop-WithMessage 'The map does not exist yet. Run Scripts\Setup.ps1 first.' }
$ue = Get-Engine $EngineRoot
$out = Join-Path $Root "Packaged\$Configuration"
Invoke-Step "Package $Configuration" $ue.Uat "BuildCookRun -project=`"$Project`" -noP4 -platform=Win64 -target=Afterbell2 -clientconfig=$Configuration -build -cook -stage -pak -iostore -compressed -prereqs -package -archive -archivedirectory=`"$out`" -utf8output -unattended"
$exe = Join-Path $out 'Windows\Afterbell2.exe'
if (-not (Test-Path $exe)) { Stop-WithMessage "Packaging reported success, but $exe is missing." }
Write-BuildRecord $ue "Package $Configuration"
Write-Host "Ready: $exe`nKeep the whole Windows folder together. The game needs the files beside the program." -ForegroundColor Green
