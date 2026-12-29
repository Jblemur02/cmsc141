<#
.SYNOPSIS
  Developers only: puts the pictures of the last camera tour next to each other in one file.
#>
param([string]$Folder = '', [string]$Out = '', [int]$First = 4, [int]$Columns = 3, [int]$Wide = 860)
. (Join-Path $PSScriptRoot 'Common.ps1')
Add-Type -AssemblyName System.Drawing
if (-not $Folder) { $Folder = Join-Path $Root 'Saved\Tour' }
if (-not $Out) { $Out = Join-Path $Root 'Saved\sheet.jpg' }
$newest = (Get-ChildItem $Folder -Filter *.png | Sort-Object LastWriteTime | Select-Object -Last 1).LastWriteTime
$files = Get-ChildItem $Folder -Filter *.png | Where-Object { $newest - $_.LastWriteTime -lt [TimeSpan]::FromMinutes(8) -and [int]$_.Name.Substring(0, 2) -ge $First } | Sort-Object Name
$high = [int]($Wide * 9 / 16)
$rows = [Math]::Ceiling($files.Count / $Columns)
$sheet = New-Object System.Drawing.Bitmap ($Wide * $Columns), ($high * $rows)
$draw = [System.Drawing.Graphics]::FromImage($sheet)
$draw.InterpolationMode = 'HighQualityBicubic'
$font = New-Object System.Drawing.Font 'Arial', 13
$i = 0
foreach ($f in $files) {
    $p = [System.Drawing.Image]::FromFile($f.FullName)
    $x = ($i % $Columns) * $Wide; $y = [Math]::Floor($i / $Columns) * $high
    $draw.DrawImage($p, $x, $y, $Wide, $high)
    $draw.DrawString($f.BaseName, $font, [System.Drawing.Brushes]::Yellow, $x + 6, $y + $high - 24)
    $p.Dispose(); $i++
}
$draw.Dispose()
$sheet.Save($Out, [System.Drawing.Imaging.ImageFormat]::Jpeg)
$sheet.Dispose()
Write-Host "$i pictures in $Out"
