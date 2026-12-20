# ZZF installer: puts ZZF and the Magnet Spike + Tonfa version ZZF is tested with into MHGU Recomp's mods folder.
# Magnet Spike + Tonfa is downloaded from its own GitHub release and checked by SHA-256 before anything is changed;
# ZZF never ships its files (they come from Monster Hunter Frontier). Runs on Windows PowerShell 5.1 and PowerShell 7.
# Every folder or file it replaces is renamed to *.backup-<time> first, so the install can be undone by hand.
param(
    [string]$RecompDir = '',   # the folder with mhgurecomp.exe; default: this script's folder, else asked
    [string]$MsZip = '',       # a Magnet-Spike-Tonfa zip already on disk, in place of the download
    [string]$MsSha256 = ''     # tests only, with -MsZip: the SHA-256 that zip must have
)
$ErrorActionPreference = 'Stop'

# The pinned Magnet Spike + Tonfa release (D75): change only together with a tested update.
$MS_URL = 'https://github.com/403JT/MHGURecomp-Magnet-Spike/releases/download/v0.5.2-beta/Magnet-Spike-Tonfa-v0.5.2.zip'
$MS_SHA = 'db02b8f4469a3bb84ca52667a185d4c9be9856afeeeb32f35529d8b32d3e6c49'
$MS_NRO_SHA = 'a4763d31ce4753784b50e99faea528795a65c70fa011a2df412a99652662c780'
$MS_FOLDER = 'Magnet-Spike'
$ZZF_FOLDER = 'MHGU-ZZF'
$NRO = 'romfs/nativeNX/plugins/magnet_spike.nro'  # forward slashes: PowerShell takes them everywhere
if ($MsSha256 -ne '' -and $MsZip -ne '') { $MS_SHA = $MsSha256.ToLowerInvariant() }  # never for the download

function Say([string]$en, [string]$es) { Write-Host "$en`n  $es" }
$script:work = ''
function Remove-Work { if ($script:work -ne '' -and (Test-Path -LiteralPath $script:work)) { Remove-Item -LiteralPath $script:work -Recurse -Force } }
function Stop-Install([string]$en, [string]$es) {
    Remove-Work
    Write-Host ''
    Say "STOPPED: $en" "PARADO: $es"
    Write-Host 'Nothing was changed. / No se ha cambiado nada.'
    exit 1
}
function Get-Sha([string]$path) { (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() }
function Get-Full([string]$path) { [IO.Path]::GetFullPath($path).TrimEnd('\', '/') }

$here = $PSScriptRoot
$source = Join-Path $here $ZZF_FOLDER
if (-not (Test-Path -LiteralPath (Join-Path $source 'romfs'))) {
    Stop-Install "the $ZZF_FOLDER folder is not next to this script: extract the whole ZZF zip first." `
        "la carpeta $ZZF_FOLDER no esta junto a este script: extrae primero el zip de ZZF entero."
}
if ($RecompDir -eq '') {
    $RecompDir = $here
    if (-not (Test-Path -LiteralPath (Join-Path $RecompDir 'mhgurecomp.exe'))) {
        $RecompDir = (Read-Host 'MHGU Recomp folder (the one with mhgurecomp.exe) / Carpeta de MHGU Recomp (la de mhgurecomp.exe)').Trim('"', ' ')
    }
}
if ($RecompDir -eq '' -or -not (Test-Path -LiteralPath (Join-Path $RecompDir 'mhgurecomp.exe'))) {
    Stop-Install "no mhgurecomp.exe in '$RecompDir'." "no hay mhgurecomp.exe en '$RecompDir'."
}
$mods = Join-Path $RecompDir 'mods'
if ((Get-Full $here).StartsWith((Get-Full $mods), [StringComparison]::OrdinalIgnoreCase)) {
    Stop-Install 'the ZZF zip was extracted inside mods: extract it into a new empty folder instead.' `
        'el zip de ZZF se extrajo dentro de mods: extraelo en una carpeta nueva y vacia.'
}
if (Test-Path -LiteralPath (Join-Path $mods 'MHGU Definitive Edition')) {
    Stop-Install 'Definitive Edition is installed: ZZF does not run beside it. Remove its folder from mods first (see INSTALL.md).' `
        'Definitive Edition esta instalado: ZZF no funciona a su lado. Quita antes su carpeta de mods (mira INSTALL.es.md).'
}
if ($null -ne (Get-Process -Name 'mhgurecomp' -ErrorAction SilentlyContinue)) {
    Stop-Install 'the game is running: close it first.' 'el juego esta abierto: cierralo primero.'
}
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$script:work = Join-Path ([IO.Path]::GetTempPath()) "zzf-install-$stamp"

# 1. Magnet Spike + Tonfa: skipped when the tested version is already there
$msDest = Join-Path $mods $MS_FOLDER
$msNow = Join-Path $msDest $NRO
if ($MsZip -eq '' -and (Test-Path -LiteralPath $msNow) -and (Get-Sha $msNow) -eq $MS_NRO_SHA) {
    Say 'Magnet Spike + Tonfa v0.5.2 is already installed.' 'Magnet Spike + Tonfa v0.5.2 ya esta instalado.'
    $msNew = $null
} else {
    New-Item -ItemType Directory -Path $script:work | Out-Null
    $zip = Join-Path $script:work 'Magnet-Spike-Tonfa.zip'
    if ($MsZip -ne '') {
        Copy-Item -LiteralPath $MsZip -Destination $zip  # also gives Expand-Archive the .zip name it insists on
    } else {
        Say 'Downloading Magnet Spike + Tonfa v0.5.2 from its GitHub release (30 MB)...' `
            'Descargando Magnet Spike + Tonfa v0.5.2 de su pagina de GitHub (30 MB)...'
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $ProgressPreference = 'SilentlyContinue'  # the progress bar makes Windows PowerShell 5.1 downloads very slow
        try { Invoke-WebRequest -Uri $MS_URL -OutFile $zip -UseBasicParsing }
        catch { Stop-Install "the download failed: $($_.Exception.Message)" "la descarga ha fallado: $($_.Exception.Message)" }
    }
    if ((Get-Sha $zip) -ne $MS_SHA) {
        Stop-Install 'the Magnet Spike + Tonfa zip is not the tested v0.5.2 (SHA-256 differs).' `
            'el zip de Magnet Spike + Tonfa no es la v0.5.2 probada (la huella SHA-256 no coincide).'
    }
    Expand-Archive -LiteralPath $zip -DestinationPath (Join-Path $script:work 'ms')
    $msNew = Join-Path (Join-Path $script:work 'ms') $MS_FOLDER
    if (-not (Test-Path -LiteralPath (Join-Path $msNew $NRO))) {
        Stop-Install "the zip has no $MS_FOLDER/$NRO." "el zip no tiene $MS_FOLDER/$NRO."
    }
}

# 2. Everything checked: now change the mods folder; on any error, put back what was there
$order = Join-Path $mods 'load_order.txt'
$moved = @()  # folders replaced so far: @(new, backup)
$orderSaved = $false
try {
    if (-not (Test-Path -LiteralPath $mods)) { New-Item -ItemType Directory -Path $mods | Out-Null }
    $installs = @()
    if ($null -ne $msNew) { $installs += , @($msNew, $msDest) }
    $installs += , @($source, (Join-Path $mods $ZZF_FOLDER))
    foreach ($pair in $installs) {
        $dest = $pair[1]
        $backup = ''
        if (Test-Path -LiteralPath $dest) {
            $backup = "$dest.backup-$stamp"
            Rename-Item -LiteralPath $dest -NewName (Split-Path $backup -Leaf)
        }
        $moved += , @($dest, $backup)
        Copy-Item -LiteralPath $pair[0] -Destination $dest -Recurse  # copy: the temp folder may be on another drive
        Say "Installed $(Split-Path $dest -Leaf)." "Instalado $(Split-Path $dest -Leaf)."
        if ($backup -ne '') { Say "Kept the old one as $(Split-Path $backup -Leaf)" "Guardado el anterior como $(Split-Path $backup -Leaf)" }
    }
    # 3. load_order.txt: the other mods keep their order; Magnet Spike, then ZZF last
    $lines = @()
    if (Test-Path -LiteralPath $order) {
        Copy-Item -LiteralPath $order -Destination "$order.backup-$stamp"
        $orderSaved = $true
        $lines = @([IO.File]::ReadAllLines($order) | Where-Object { $_.Trim() -ne '' -and $_.Trim() -ne $MS_FOLDER -and $_.Trim() -ne $ZZF_FOLDER })
    }
    $lines += $MS_FOLDER, $ZZF_FOLDER
    [IO.File]::WriteAllText($order, (($lines -join "`n") + "`n"))  # UTF-8 without BOM, as Recomp writes it
    Say "load_order.txt: $($lines -join ', ')" "load_order.txt: $($lines -join ', ')"
} catch {
    $why = $_.Exception.Message
    [array]::Reverse($moved)
    foreach ($pair in $moved) {
        if (Test-Path -LiteralPath $pair[0]) { Remove-Item -LiteralPath $pair[0] -Recurse -Force }
        if ($pair[1] -ne '') { Rename-Item -LiteralPath $pair[1] -NewName (Split-Path $pair[0] -Leaf) }
    }
    if ($orderSaved) { Move-Item -LiteralPath "$order.backup-$stamp" -Destination $order -Force }
    Stop-Install "$why (what was there before is back in place)" "$why (lo que habia antes vuelve a estar en su sitio)"
}

Remove-Work
Write-Host ''
Say 'Done. Start the game; log.txt should say "zzf: ... on, stand-alone". This extracted folder can be deleted now.' `
    'Listo. Abre el juego; log.txt debe decir "zzf: ... on, stand-alone". Ya puedes borrar esta carpeta extraida.'
