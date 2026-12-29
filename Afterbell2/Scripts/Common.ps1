# Shared helpers. The other scripts load this file, it does nothing by itself.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 3
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root 'Afterbell2.uproject'

function Stop-WithMessage([string]$Text) { Write-Host $Text -ForegroundColor Red; exit 1 }

# Finds Unreal Engine. Order: -EngineRoot, the AFTERBELL_UE variable, the version named in the project, then the newest installed one.
function Get-Engine([string]$EngineRoot) {
    $found = [System.Collections.Generic.List[string]]::new()
    if ($EngineRoot) { $found.Add($EngineRoot) }
    elseif ($env:AFTERBELL_UE) { $found.Add($env:AFTERBELL_UE) }
    else {
        $wanted = (Get-Content $Project -Raw | ConvertFrom-Json).EngineAssociation
        $installed = @()
        $key = 'HKLM:\SOFTWARE\EpicGames\Unreal Engine'
        if (Test-Path $key) {
            $installed += Get-ChildItem $key | ForEach-Object {
                $folder = (Get-ItemProperty $_.PSPath).PSObject.Properties['InstalledDirectory']
                if ($folder) { [pscustomobject]@{ Version = $_.PSChildName; Path = $folder.Value } }
            }
        }
        # The launcher of late 2026 lists its engines per user, by version. Engines built from source are there too, by a long id.
        $key = 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds'
        if (Test-Path $key) {
            $installed += (Get-ItemProperty $key).PSObject.Properties | Where-Object { $_.Name -match '^\d+\.\d+$' } |
                ForEach-Object { [pscustomobject]@{ Version = $_.Name; Path = $_.Value } }
        }
        $launcher = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
        if (Test-Path $launcher) {
            $installed += (Get-Content $launcher -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -match '^UE_(\d+\.\d+)$' } |
                ForEach-Object { [pscustomobject]@{ Version = $_.AppName.Substring(3); Path = $_.InstallLocation } }
        }
        $installed = @($installed | Where-Object { $_ -and $_.Version -match '^\d+\.\d+$' } | Sort-Object { [version]$_.Version } -Descending)
        foreach ($each in $installed) { if ($each.Version -eq $wanted) { $found.Add($each.Path) } }
        foreach ($each in $installed) { $found.Add($each.Path) }
    }
    foreach ($path in $found) {
        $file = [IO.Path]::Combine($path, 'Engine\Build\Build.version')   # Join-Path fails when the drive is not connected
        if (-not (Test-Path $file)) { continue }
        $v = Get-Content $file -Raw | ConvertFrom-Json
        if ($v.MajorVersion -ne 5 -or $v.MinorVersion -lt 6) { continue }
        return [pscustomobject]@{
            Root    = (Resolve-Path $path).Path
            Short   = "$($v.MajorVersion).$($v.MinorVersion)"
            Version = "$($v.MajorVersion).$($v.MinorVersion).$($v.PatchVersion), changelist $($v.Changelist)"
            Editor  = Join-Path $path 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
            Build   = Join-Path $path 'Engine\Build\BatchFiles\Build.bat'
            Uat     = Join-Path $path 'Engine\Build\BatchFiles\RunUAT.bat'
        }
    }
    Stop-WithMessage 'Unreal Engine 5.6 or newer was not found. Install it with the Epic Games Launcher, or pass -EngineRoot "C:\Path\To\UE_5.8".'
}

# Visual Studio 2022 or newer, with the C++ tools. Older ones may also be installed, but Unreal no longer takes them.
function Get-Compiler {
    $where = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $where)) { return $null }
    $json = (& $where -latest -version 17.8 -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -format json) -join "`n"
    $all = @($json | ConvertFrom-Json | ForEach-Object { $_ })
    if ($all.Count -eq 0) { return $null }
    $vs = $all[0]
    $file = Join-Path $vs.installationPath 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt'
    $tools = if (Test-Path $file) { (Get-Content $file -Raw).Trim() } else { 'unknown' }
    return "$($vs.displayName) $($vs.installationVersion), MSVC toolset $tools"
}

# Each engine lists the compiler toolsets it was made with. A newer toolset can fail inside the engine's own files.
# Returns a warning, or nothing when a listed toolset is installed. Unreal picks a listed one by itself.
function Test-Toolset($Engine) {
    $file = Join-Path $Engine.Root 'Engine\Config\Windows\Windows_SDK.json'
    $where = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $file) -or -not (Test-Path $where)) { return }
    $text = (Get-Content $file | ForEach-Object { $_ -replace '//[^"]*$', '' }) -join "`n"
    $text = $text -replace ',(\s*[\]}])', '$1'
    try { $list = ($text | ConvertFrom-Json).PSObject.Properties['PreferredVisualCppVersions'] } catch { return }   # only a hint, so never stop here
    if (-not $list) { return }
    $wanted = @($list.Value | ForEach-Object { if ("$_" -match '^\s*(\d+\.\d+)') { $Matches[1] } } | Select-Object -Unique)
    if ($wanted.Count -eq 0) { return }
    $have = @(& $where -all -products '*' -property installationPath | ForEach-Object {
            $folder = Join-Path $_ 'VC\Tools\MSVC'
            # Visual Studio can leave a folder with only half of a toolset, so look for the headers.
            if (Test-Path $folder) { Get-ChildItem $folder -Directory | Where-Object { Test-Path (Join-Path $_.FullName 'include\vector') } | ForEach-Object { $_.Name } }
        })
    foreach ($version in $have) { foreach ($each in $wanted) { if ($version.StartsWith("$each.")) { return } } }
    return "Unreal $($Engine.Short) was made with MSVC toolset $($wanted -join ' or '), but $(if ($have.Count) { 'only ' + ($have -join ', ') } else { 'none' }) is installed. " +
        "If compiling fails, open the Visual Studio Installer, choose Modify > Individual components and add the MSVC build tools $($wanted[0])."
}

# Waits for this one program. "Start-Process -Wait" would also wait for helpers that Unreal leaves running, such as its trace server.
function Invoke-Program([string]$Program, [string]$Arguments) {
    $run = Start-Process -FilePath $Program -ArgumentList $Arguments -NoNewWindow -PassThru
    $null = $run.Handle   # Windows PowerShell 5.1 loses the exit code without this line
    $run.WaitForExit()
    return $run.ExitCode
}

# Runs a program, shows its output, and stops the script when it fails.
function Invoke-Step([string]$What, [string]$Program, [string]$Arguments) {
    Write-Host "== $What" -ForegroundColor Cyan
    $code = Invoke-Program $Program $Arguments
    if ($code -ne 0) { Stop-WithMessage "$What failed with code $code. The lines above say why." }
}

function Write-BuildRecord($Engine, [string]$Step) {
    $folder = Join-Path $Root 'Saved'
    New-Item -ItemType Directory -Force $folder | Out-Null
    $plugins = (Get-Content $Project -Raw | ConvertFrom-Json).Plugins | ForEach-Object { $_.Name }
    @(
        "Date:     $(Get-Date -Format 'yyyy-MM-dd HH:mm')"
        "Step:     $Step"
        "Engine:   $($Engine.Version)"
        "Compiler: $(Get-Compiler)"
        "Plugins:  $($plugins -join ', ')"
        ''
    ) | Add-Content (Join-Path $folder 'BuildRecord.txt')
}
