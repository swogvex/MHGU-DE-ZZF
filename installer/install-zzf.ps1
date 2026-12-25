# ZZF installer: puts ZZF and the player's own files (player-files.sha256 lists them) into MHGU Recomp's mods folder as
# one mod, MHGU-ZZF. ZZF never ships those files: they are made from Monster Hunter games (INSTALL.md, section 2).
# Runs on Windows PowerShell 5.1 and PowerShell 7. What it replaces is moved to zzf-backups\<time> next to
# mhgurecomp.exe first (never inside mods, where Recomp could load it), so the install can be undone by hand.
param(
    [string]$RecompDir = '',   # the folder with mhgurecomp.exe; default: the folder of INSTALL-ZZF.bat, else asked
    [string]$PlayerFiles = '', # the player's own files; default: the player-files folder next to INSTALL-ZZF.bat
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

$here = $PSScriptRoot               # zzf-files, inside the extracted zip
$top = Split-Path -Parent $here
$source = Join-Path $here $ZZF_FOLDER
if (-not (Test-Path -LiteralPath (Join-Path $source 'romfs'))) {
    Stop-Install "the $ZZF_FOLDER folder is missing: extract the whole ZZF zip first." `
        "la carpeta $ZZF_FOLDER no esta: extrae primero el zip de ZZF entero."
}
if ($RecompDir -eq '') {
    $RecompDir = $top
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
if ($PlayerFiles -eq '') { $PlayerFiles = Join-Path $top 'player-files' }
$dest = Join-Path $mods $ZZF_FOLDER
$list = @([IO.File]::ReadAllLines((Join-Path $here 'player-files.sha256')) | Where-Object { $_ -ne '' } |
    ForEach-Object { , @($_.Substring(0, 64), $_.Substring(66)) })  # "<sha-256>  <path>", as sha256sum writes it
# A file the player did not bring again is taken from the ZZF already installed, so an update only needs the new ones.
$files = @(foreach ($line in $list) {
        $found = @(@($PlayerFiles, $dest) | ForEach-Object { Join-Path $_ $line[1] } |
            Where-Object { Test-Path -LiteralPath $_ -PathType Leaf })
        $right = @($found | Where-Object { (Get-Sha $_) -eq $line[0] })  # an old player-files folder never wins
        [pscustomobject]@{ Name = $line[1]; Right = $right.Count -gt 0; From = @($right + $found)[0] }
    })
$missing = @($files | Where-Object { -not $_.From })
if ($missing.Count -gt 0) {
    $missing | ForEach-Object { Write-Host "  - $($_.Name)" }
    Stop-Install "$($missing.Count) of the $($files.Count) player files are missing, those listed above. Put them in '$PlayerFiles' (INSTALL.md, section 2)." `
        "faltan $($missing.Count) de los $($files.Count) archivos del jugador, los de la lista de arriba. Ponlos en '$PlayerFiles' (INSTALL.es.md, apartado 2)."
}
$other = @($files | Where-Object { -not $_.Right })
if ($other.Count -gt 0) {
    $other | ForEach-Object { Write-Host "  - $($_.Name)" }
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
    foreach ($file in $files) {
        $from = $file.From
        if ($from.StartsWith("$dest\") -or $from.StartsWith("$dest/")) { $from = Join-Path (Join-Path $backups $ZZF_FOLDER) $file.Name }
        $to = Join-Path $dest $file.Name
        New-Item -ItemType Directory -Path (Split-Path $to) -Force | Out-Null
        Copy-Item -LiteralPath $from -Destination $to
    }
    Say "Installed $ZZF_FOLDER with $($files.Count) player files." "Instalado $ZZF_FOLDER con $($files.Count) archivos del jugador."
    # load_order.txt: the other mods keep their order, ZZF goes last; Recomp marks a mod turned off as "# off: <name>"
    $ours = "^\s*(#\s*off:\s*)?($MS_FOLDER|$ZZF_FOLDER)\s*$"
    $lines = @($lines | Where-Object { $_.Trim() -ne '' -and $_ -notmatch $ours })
    $lines += $ZZF_FOLDER
    [IO.File]::WriteAllText($order, (($lines -join "`n") + "`n"))  # UTF-8 without BOM, as Recomp writes it
    Copy-Item -LiteralPath (Join-Path $here 'UPDATE-ZZF.bat') -Destination $RecompDir -Force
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
Say 'Done. To play, open mhgurecomp.exe. To get a new version of ZZF later, open UPDATE-ZZF.bat, next to it.' `
    'Listo. Para jugar, abre mhgurecomp.exe. Para tener mas adelante una version nueva de ZZF, abre UPDATE-ZZF.bat, que esta al lado.'
