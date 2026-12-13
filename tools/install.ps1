# Installs LuzHook and the Luz family into a layer's mods folder:
#   powershell -ExecutionPolicy Bypass -File install.ps1 -Mods "<layer>\mods"
# From the release zip (mods\ beside this script) or from a build (build\Release, build\luz\Release).
# Without -Mods: every known layer mods folder that exists (VIctory, darner, larp).
#
# Moves what it replaces into <mods>\_before-luzhook-<time>\ instead of deleting it: ViceHook.dll and ViceMenu (they
# would keep LuzHook off), and Luz 0.3 / LuzMenu 0.1 files from before mods\Luz. Their settings move into
# mods\Luz\settings, so nothing set in Luz or LuzMenu is lost. Close the game first: a loaded DLL can't be replaced.
param([string[]]$Mods)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot

# Where the files come from.
$zip = Join-Path $here 'mods'
$repo = Split-Path -Parent $here
if (Test-Path (Join-Path $zip 'LuzHook.dll')) {
    $hook = Join-Path $zip 'LuzHook.dll'
    $plugins = Join-Path $zip 'Luz'
    $parkPhoto = Join-Path $plugins 'previews\park.jpg'
    $pluginFiles = Get-ChildItem $plugins -File | ForEach-Object FullName
} elseif (Test-Path (Join-Path $repo 'build\Release\LuzHook.dll')) {
    $hook = Join-Path $repo 'build\Release\LuzHook.dll'
    $parkPhoto = Join-Path $repo 'brand\shots\ingame-2-park-car.jpg'
    $pluginFiles = @('Luz.asi', 'LuzMenu.asi' | ForEach-Object { Join-Path $repo "build\luz\Release\$_" }) +
                   @('LuzHook.luz.json', 'LuzMenu.luz.json', 'worldsmith.luz.json' | ForEach-Object { Join-Path $repo "luz\manifests\$_" })
} else {
    throw 'No LuzHook.dll: run this from the release zip, or build first (cmake --build build --config Release).'
}

if (-not $Mods) {
    $Mods = @("$env:LOCALAPPDATA\victory\mods", "$env:LOCALAPPDATA\darner\mods", "$env:LOCALAPPDATA\larp\mods") |
        Where-Object { Test-Path $_ }
    if ($env:DARNER_HOME -and (Test-Path "$env:DARNER_HOME\mods")) { $Mods += "$env:DARNER_HOME\mods" }
    if (-not $Mods) { throw 'No layer mods folder found: give one with -Mods "<layer>\mods".' }
}

foreach ($dir in $Mods) {
    if (-not (Test-Path $dir)) { New-Item -ItemType Directory $dir | Out-Null }
    $home_ = Join-Path $dir 'Luz'
    $settings = Join-Path $home_ 'settings'
    New-Item -ItemType Directory -Force $settings | Out-Null
    $backup = Join-Path $dir ('_before-luzhook-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
    $moved = @()
    function Move-Aside([string]$path) {
        if (-not (Test-Path $path)) { return }
        if (-not (Test-Path $backup)) { New-Item -ItemType Directory $backup | Out-Null }
        Move-Item $path $backup -Force
        $script:moved += (Split-Path -Leaf $path)
    }
    # Settings of Luz 0.3 (mods\Luz\*.txt|ini) and LuzMenu 0.1 (mods\LuzMenu\LuzMenu.ini) into mods\Luz\settings.
    foreach ($f in 'Luz.ini', 'profiles.txt') {
        $old = Join-Path $home_ $f
        if ((Test-Path $old) -and -not (Test-Path (Join-Path $settings $f))) { Move-Item $old $settings }
    }
    # An old session names mods of the old layout (ViceMenu ...): closed, so the safe start offers nothing stale.
    $oldSession = Join-Path $home_ 'session.txt'
    if (Test-Path $oldSession) {
        Remove-Item $oldSession
        if (-not (Test-Path (Join-Path $settings 'session.txt'))) {
            Set-Content (Join-Path $settings 'session.txt') "pid=0`r`nrunning=0" -Encoding ascii -NoNewline
        }
    }
    Remove-Item (Join-Path $home_ 'resume.txt') -ErrorAction SilentlyContinue
    $oldMenu = Join-Path $dir 'LuzMenu\LuzMenu.ini'
    if ((Test-Path $oldMenu) -and -not (Test-Path (Join-Path $settings 'LuzMenu.ini'))) { Copy-Item $oldMenu $settings }
    # What would load twice or keep LuzHook off.
    foreach ($f in 'ViceHook.dll', 'ViceHook.log', 'ViceMenu.asi', 'ViceMenu.asi.off', 'ViceMenu.ini', 'ViceMenu.luz.json',
                   'ViceConsole.log', 'ViceTrace.log', 'Luz.asi', 'LuzMenu.asi', 'LuzMenu.asi.off', 'LuzMenu.luz.json',
                   'worldsmith.luz.json', 'LuzMenu') {
        Move-Aside (Join-Path $dir $f)
    }
    Copy-Item $hook $dir -Force
    foreach ($f in $pluginFiles) { Copy-Item $f $home_ -Force }
    if (Test-Path -LiteralPath $parkPhoto) {
        $previews = Join-Path $home_ 'previews'
        New-Item -ItemType Directory -Force -Path $previews | Out-Null
        Copy-Item -LiteralPath $parkPhoto -Destination (Join-Path $previews 'park.jpg') -Force
    }
    Write-Output "LuzHook installed in $dir (plugins in $home_)"
    if ($moved) { Write-Output "  moved aside into $(Split-Path -Leaf $backup): $($moved -join ', ')" }
}
