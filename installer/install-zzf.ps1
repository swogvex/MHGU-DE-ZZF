# ZZF installer: puts ZZF and the player's own files (player-files.sha256 lists them) into MHGU Recomp's mods folder as
# one mod, MHGU-ZZF. ZZF never ships those files: they are made from Monster Hunter games (INSTALL.md, section 2).
# Runs on Windows PowerShell 5.1 and PowerShell 7. What it replaces is moved to zzf-backups\<time> next to
# mhgurecomp.exe first (never inside mods, where Recomp could load it), so the install can be undone by hand.
param(
    [string]$RecompDir = '',   # the folder with mhgurecomp.exe; default: this script's folder, else asked
    [string]$PlayerFiles = '', # the player's own files; default: the player-files folder next to this script
    [switch]$Yes               # do not ask before taking 403JT's Magnet-Spike out
)
$ErrorActionPreference = 'Stop'

$MS_FOLDER = 'Magnet-Spike'  # 403JT's mod: the same weapons, so the two never run together
$ZZF_FOLDER = 'MHGU-ZZF'

function Say([string]$en, [string]$es) { Write-Host "$en`n  $es" }
function Stop-Install([string]$en, [string]$es) {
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
$RecompDir = (Resolve-Path -LiteralPath $RecompDir).ProviderPath
$mods = Join-Path $RecompDir 'mods'
if (((Get-Full $here) + '/').Replace('\', '/').StartsWith(((Get-Full $mods) + '/').Replace('\', '/'), [StringComparison]::OrdinalIgnoreCase)) {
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
if ($PlayerFiles -eq '') { $PlayerFiles = Join-Path $here 'player-files' }
$list = @([IO.File]::ReadAllLines((Join-Path $here 'player-files.sha256')) | Where-Object { $_ -ne '' } |
    ForEach-Object { , @($_.Substring(0, 64), $_.Substring(66)) })  # "<sha-256>  <path>", as sha256sum writes it
$missing = @($list | Where-Object { -not (Test-Path -LiteralPath (Join-Path $PlayerFiles $_[1]) -PathType Leaf) })
if ($missing.Count -gt 0) {
    $missing | ForEach-Object { Write-Host "  - $($_[1])" }
    Stop-Install "$($missing.Count) of the $($list.Count) player files listed above are missing in '$PlayerFiles' (INSTALL.md, section 2)." `
        "faltan $($missing.Count) de los $($list.Count) archivos del jugador, los de la lista de arriba, en '$PlayerFiles' (INSTALL.es.md, apartado 2)."
}
$other = @($list | Where-Object { (Get-Sha (Join-Path $PlayerFiles $_[1])) -ne $_[0] })
if ($other.Count -gt 0) {
    $other | ForEach-Object { Write-Host "  - $($_[1])" }
    Say 'NOTE: the files above are not the ones ZZF was tested with. They are installed anyway.' `
        'AVISO: los archivos de arriba no son los que se probaron con ZZF. Se instalan igualmente.'
}
if (-not $Yes -and (Test-Path -LiteralPath (Join-Path $mods $MS_FOLDER))) {
    Say "403JT's Magnet-Spike is installed and will be taken out. First, with it still installed: equip a base-game weapon, clear the equipment sets that use its weapons, sell those weapons, save and back up your save." `
        'El Magnet-Spike de 403JT esta instalado y se va a retirar. Antes, con el todavia puesto: equipate un arma del juego base, borra los sets con sus armas, vende esas armas, guarda y copia tu partida.'
    $answer = ''
    try { $answer = [string](Read-Host 'Done? Y = continue / Hecho? S = seguir') } catch { Write-Verbose 'no console: same as no' }
    if (-not ($answer -match '^\s*[ysYS]')) { Stop-Install 'you did not confirm.' 'no lo has confirmado.' }
}
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$backups = Join-Path (Join-Path $RecompDir 'zzf-backups') $stamp

# Everything checked: now change the mods folder; on any error, put back what was there
$order = Join-Path $mods 'load_order.txt'
$dest = Join-Path $mods $ZZF_FOLDER
$moved = @()  # folders renamed so far: @(path, backup)
$copying = $false
$orderSaved = $false
try {
    if (-not (Test-Path -LiteralPath $mods)) { New-Item -ItemType Directory -Path $mods | Out-Null }
    New-Item -ItemType Directory -Path $backups | Out-Null
    $hadOrder = Test-Path -LiteralPath $order
    # with no load_order.txt Recomp loads every folder: list them, so the new file turns none off
    $lines = @(Get-ChildItem -LiteralPath $mods -Directory | Sort-Object Name | ForEach-Object { $_.Name })
    if ($hadOrder) {
        Copy-Item -LiteralPath $order -Destination $backups
        $orderSaved = $true
        $lines = @([IO.File]::ReadAllLines($order))
    }
    foreach ($old in $dest, (Join-Path $mods $MS_FOLDER)) {
        if (-not (Test-Path -LiteralPath $old)) { continue }
        $backup = Join-Path $backups (Split-Path $old -Leaf)
        Move-Item -LiteralPath $old -Destination $backup
        $moved += , @($old, $backup)
        Say "Kept the old $(Split-Path $old -Leaf) in $backup" "Guardado el $(Split-Path $old -Leaf) anterior en $backup"
    }
    $copying = $true
    Copy-Item -LiteralPath $source -Destination $dest -Recurse
    foreach ($file in $list) {
        $to = Join-Path $dest $file[1]
        New-Item -ItemType Directory -Path (Split-Path $to) -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $PlayerFiles $file[1]) -Destination $to
    }
    Say "Installed $ZZF_FOLDER with $($list.Count) player files." "Instalado $ZZF_FOLDER con $($list.Count) archivos del jugador."
    # load_order.txt: the other mods keep their order, ZZF goes last; Recomp marks a mod turned off as "# off: <name>"
    $ours = "^\s*(#\s*off:\s*)?($MS_FOLDER|$ZZF_FOLDER)\s*$"
    $lines = @($lines | Where-Object { $_.Trim() -ne '' -and $_ -notmatch $ours })
    $lines += $ZZF_FOLDER
    [IO.File]::WriteAllText($order, (($lines -join "`n") + "`n"))  # UTF-8 without BOM, as Recomp writes it
    Say "load_order.txt: $($lines -join ', ')" "load_order.txt: $($lines -join ', ')"
} catch {
    $why = $_.Exception.Message
    $left = @()  # each step on its own: one that fails must not stop the others
    try { if ($copying -and (Test-Path -LiteralPath $dest)) { Remove-Item -LiteralPath $dest -Recurse -Force } } catch { $left += $dest }
    foreach ($pair in $moved) { try { Move-Item -LiteralPath $pair[1] -Destination $pair[0] } catch { $left += $pair[0] } }
    try {
        if ($orderSaved) { Copy-Item -LiteralPath (Join-Path $backups 'load_order.txt') -Destination $order -Force }
        elseif (-not $hadOrder -and (Test-Path -LiteralPath $order)) { Remove-Item -LiteralPath $order }
    } catch { $left += $order }
    if ($left.Count -gt 0) {
        Say "FAILED: $why. NOT put back: $($left -join ', '). Your files are in $backups" `
            "ERROR: $why. SIN devolver a su sitio: $($left -join ', '). Tus archivos estan en $backups"
        exit 1
    }
    if (Test-Path -LiteralPath $backups) { Remove-Item -LiteralPath $backups -Recurse -Force }  # only copies are left in it
    Stop-Install "$why (what was there before is back in place)" "$why (lo que habia antes vuelve a estar en su sitio)"
}

Write-Host ''
Say 'Done. Start the game; log.txt should say "zzf: ... on". Keep your player-files folder for the next update.' `
    'Listo. Abre el juego; log.txt debe decir "zzf: ... on". Guarda tu carpeta player-files para la proxima version.'
