<#
.SYNOPSIS
  Starts browser play: Epic's signalling server and player page, then the packaged game. Prints one link.
.PARAMETER Share
  Prints a link with this computer's network address, for playing from another computer nearby. Every link carries a new secret code,
  and nobody can connect without it. Do not forward the port to the internet: the link is not encrypted.
.PARAMETER Session
  Keeps this player's saves apart from everyone else's. Use the same name again to continue.
#>
param([ValidateSet('Development', 'Shipping')][string]$Configuration = 'Shipping', [string]$Session = 'browser', [int]$Port = 8080, [int]$StreamerPort = 8888,
    [int]$Width = 1920, [int]$Height = 1080, [switch]$Share, [string]$EngineRoot)
. (Join-Path $PSScriptRoot 'Common.ps1')

if ($Session -notmatch '^[A-Za-z0-9-]{1,40}$') { Stop-WithMessage 'A session name may hold letters, digits and dashes, up to 40.' }
$state = Join-Path $Root 'Saved\BrowserPlay.json'
if (Test-Path $state) { Stop-WithMessage 'Browser play is already running. Run Scripts\StopBrowserPlay.ps1 first.' }
$exe = Join-Path $Root "Packaged\$Configuration\Windows\Afterbell2.exe"
if (-not (Test-Path $exe)) { Stop-WithMessage "There is no packaged game at $exe. Run Scripts\Package.ps1 -Configuration $Configuration first." }
if (-not (Get-Command git -ErrorAction SilentlyContinue)) { Stop-WithMessage 'Git is needed once, to download the player page from Epic.' }

# The player page must match the engine's Pixel Streaming plugin, so the branch follows the engine version.
$ue = Get-Engine $EngineRoot
$branch = "UE$($ue.Short)"
$infra = Join-Path $Root 'PixelStreamingInfrastructure'
if (-not (Test-Path $infra)) { Invoke-Step "Download Epic's player page, branch $branch" 'git' "clone --depth 1 --branch $branch https://github.com/EpicGames/PixelStreamingInfrastructure.git `"$infra`"" }
$have = (& git -C $infra rev-parse --abbrev-ref HEAD).Trim()
if ($have -ne $branch) { Stop-WithMessage "The folder PixelStreamingInfrastructure holds $have, but this engine needs $branch. Delete the folder and start again." }

foreach ($p in $Port, $StreamerPort) {
    if (Get-NetTCPConnection -State Listen -LocalPort $p -ErrorAction SilentlyContinue) { Stop-WithMessage "Port $p is in use by another program. Choose another with -Port or -StreamerPort." }
}
$bytes = [byte[]]::new(18)
$random = [System.Security.Cryptography.RandomNumberGenerator]::Create()
$random.GetBytes($bytes)
$token = [Convert]::ToBase64String($bytes).Replace('+', '-').Replace('/', '_')
$tokenFile = Join-Path $Root 'Saved\BrowserPlay.token'
New-Item -ItemType Directory -Force (Join-Path $Root 'Saved') | Out-Null
Set-Content $tokenFile $token -NoNewline -Encoding ascii

$address = 'localhost'
if ($Share) {
    $net = Get-NetIPConfiguration | Where-Object { $_.IPv4DefaultGateway } | Select-Object -First 1
    $address = if ($net) { @($net.IPv4Address)[0].IPAddress }
    if (-not $address) { Stop-WithMessage 'This computer has no network address to share.' }
    Write-Host 'Windows may ask whether Node.js may use the network. Allow it for private networks only.'
}
$public = if ($Share) { $address } else { '127.0.0.1' }

# One player at a time: a second visitor is turned away instead of sharing the controls.
# Naming the address here also stops Epic's script from asking a website for your public one.
$server = Join-Path $infra 'SignallingWebServer\platform_scripts\cmd\start.bat'
$log = Join-Path $Root 'Saved\Logs'
New-Item -ItemType Directory -Force $log | Out-Null
$arguments = "/c `"`"$server`" --publicip $public -- --max_players 1 --player_port $Port --streamer_port $StreamerPort --streamer_host 127.0.0.1 --player_token_file `"$tokenFile`" < NUL`""
$signal = Start-Process -FilePath $env:ComSpec -ArgumentList $arguments -WindowStyle Minimized -PassThru -RedirectStandardOutput (Join-Path $log 'Signalling.log') -RedirectStandardError (Join-Path $log 'SignallingErrors.log')
@{ Signalling = $signal.Id; Game = 0 } | ConvertTo-Json | Set-Content $state

Write-Host 'Waiting for the player page. The first start installs its parts and takes a few minutes.'
$limit = (Get-Date).AddMinutes(10)
while (-not (Get-NetTCPConnection -State Listen -LocalPort $Port -ErrorAction SilentlyContinue)) {
    if ($signal.HasExited -or (Get-Date) -gt $limit) { & (Join-Path $PSScriptRoot 'StopBrowserPlay.ps1'); Stop-WithMessage 'The signalling server did not start. Look in Saved\Logs\Signalling.log.' }
    Start-Sleep -Seconds 2
}
$game = Start-Process -FilePath $exe -PassThru -ArgumentList "-PixelStreamingSignallingURL=ws://127.0.0.1:$StreamerPort -PixelStreamingID=Afterbell -AfterbellBrowser -AfterbellSession=$Session -RenderOffscreen -Windowed -ForceRes -ResX=$Width -ResY=$Height -AudioMixer"
@{ Signalling = $signal.Id; Game = $game.Id } | ConvertTo-Json | Set-Content $state

# The player page passes the code on inside the address of its connection.
$connection = [uri]::EscapeDataString("ws://${address}:$Port/?token=$token")
Write-Host "`nPlay here:`nhttp://${address}:$Port/?ss=$connection&StreamerId=Afterbell&AutoConnect=true&AutoPlayVideo=true&HoveringMouse=false`n" -ForegroundColor Green
Write-Host 'Stop with Scripts\StopBrowserPlay.ps1. In the browser, P or the button at the top right pauses, because the browser keeps Esc.'
