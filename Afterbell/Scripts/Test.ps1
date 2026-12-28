<#
.SYNOPSIS
  Runs the rules' tests, then the project's automation tests inside Unreal.
#>
param([string]$EngineRoot, [switch]$RulesOnly)
. (Join-Path $PSScriptRoot 'Common.ps1')

if (Get-Command cmake -ErrorAction SilentlyContinue) {
    $build = Join-Path $Root 'Build\Offline'
    Invoke-Step 'Configure the rules tests' 'cmake' "-S `"$Root\Tools\Offline`" -B `"$build`""
    Invoke-Step 'Compile the rules tests' 'cmake' "--build `"$build`" --config RelWithDebInfo --parallel"
    Invoke-Step 'Run the rules tests' 'ctest' "--test-dir `"$build`" -C RelWithDebInfo --output-on-failure --parallel 4"
}
else { Write-Warning 'CMake is not installed, so the rules tests were skipped.' }
if ($RulesOnly) { return }

$ue = Get-Engine $EngineRoot
$report = Join-Path $Root 'Saved\TestReport'
if (Test-Path $report) { Remove-Item $report -Recurse }
Write-Host '== Run the tests inside Unreal' -ForegroundColor Cyan
$null = Start-Process -FilePath $ue.Editor -NoNewWindow -PassThru -Wait -ArgumentList "`"$Project`" -ExecCmds=`"Automation RunTests Afterbell; Quit`" -ReportExportPath=`"$report`" -TestExit=`"Automation Test Queue Empty`" -unattended -nullrhi -nosplash -stdout"
$index = Join-Path $report 'index.json'
if (-not (Test-Path $index)) { Stop-WithMessage 'Unreal wrote no test report. Look in Saved\Logs\Afterbell.log.' }
$result = Get-Content $index -Raw | ConvertFrom-Json
$passed = $result.succeeded + $result.succeededWithWarnings
Write-Host "Passed: $passed, failed: $($result.failed)"
if ($result.failed -gt 0 -or $passed -eq 0) { exit 1 }
