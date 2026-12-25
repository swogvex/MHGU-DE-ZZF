# ZZF updater: UPDATE-ZZF.bat, next to mhgurecomp.exe, runs it. It asks GitHub for the latest ZZF, downloads only ZZF's
# zip (never the game nor the player's files), checks it and runs its installer. It never touches the saves.
param(
    [string]$Api = 'https://api.github.com/repos/swogvex/MHGU-ZZF/releases/latest'  # another address only in the tests
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'  # Windows PowerShell downloads many times slower with the bar on
[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12

function Say([string]$en, [string]$es) { Write-Host "$en`n  $es" }

$recomp = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)  # <Recomp>\mods\MHGU-ZZF
$here = [version]([IO.File]::ReadAllText((Join-Path $PSScriptRoot 'version.txt')).Trim() -replace '-.*', '')  # 0.5.0-dev counts as 0.5.0
$work = Join-Path ([IO.Path]::GetTempPath()) ('zzf-update-' + [guid]::NewGuid().ToString('N'))
$code = 0
try {
    if ($null -ne (Get-Process -Name 'mhgurecomp' -ErrorAction SilentlyContinue)) {
        throw 'the game is running, close it first / el juego esta abierto, cierralo primero'
    }
    $release = Invoke-RestMethod -Uri $Api -UseBasicParsing
    $latest = [version]($release.tag_name -replace '^v', '')
    if ($latest -le $here) {
        Say "ZZF $here is up to date." "ZZF $here ya esta al dia."
        exit 0
    }
    $asset = @($release.assets | Where-Object { $_.name -eq "MHGU-ZZF-$latest.zip" })
    if ($asset.Count -ne 1 -or $asset[0].digest -notmatch '^sha256:[0-9a-f]{64}$') {
        throw "version $latest has no zip that can be checked / la version $latest no tiene un zip que se pueda comprobar"
    }
    Say "Downloading ZZF $latest (you have $here)..." "Descargando ZZF $latest (tienes la $here)..."
    New-Item -ItemType Directory -Path $work | Out-Null
    $zip = Join-Path $work 'zzf.zip'
    Invoke-WebRequest -Uri $asset[0].browser_download_url -OutFile $zip -UseBasicParsing
    if ('sha256:' + (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant() -ne $asset[0].digest) {
        throw 'the download is damaged, try again / la descarga esta danada, prueba otra vez'
    }
    Expand-Archive -LiteralPath $zip -DestinationPath (Join-Path $work 'zzf')
    $install = Join-Path $work 'zzf\zzf-files\install-zzf.ps1'
    $new = Join-Path $recomp 'player-files'  # where new player files go when a version needs them
    $shell = (Get-Process -Id $PID).Path
    & $shell -NoProfile -ExecutionPolicy Bypass -File $install -RecompDir $recomp -PlayerFiles $new
    $code = $LASTEXITCODE
} catch {
    Say "NOT UPDATED: $($_.Exception.Message)" 'SIN ACTUALIZAR. No se ha cambiado nada.'
    $code = 1
} finally {
    if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue }
}
exit $code
