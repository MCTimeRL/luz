# Makes a release's downloads in dist\ from a Release build (cmake --build build --config Release):
#   LuzInstaller-v<version>-win64.exe  native installer & updater (recommended: VODKA auto-detect, dependencies, hot-reload)
#   LuzHook-v<version>-win64.zip       LuzHook.dll + LuzHook.luz.json (used by Luz Installer)
#   Luz-v<version>-win64.zip           Luz.asi + previews/park.jpg (used by Luz Installer)
#   LuzMenu-v<version>-win64.zip       LuzMenu.asi + LuzMenu.luz.json (used by Luz Installer)
#   Luz-v<version>-windows-x64.zip     everything in one manual zip: mods\, SDK\, install.ps1, docs
#   LuzHook-v<version>-sdk.zip         for plugin authors: LuzHook.dll, SDK\, schema, example manifest, plugin guide
#   Luz.asi, LuzMenu.asi               single plugin binaries
#   SHA256SUMS.txt
#   powershell -ExecutionPolicy Bypass -File tools\package.ps1 [-Version 1.0.0-rc.2]
param([string]$Version = '1.0.0-rc.2')
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
    $cmake = 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
}
$dist = Join-Path $repo 'dist'
if (Test-Path $dist) {
    Move-Item -LiteralPath $dist -Destination (Join-Path $repo ('build\dist-backup-' + [guid]::NewGuid()))
}
$stage = Join-Path $dist 'stage'
& $cmake --install (Join-Path $repo 'build') --prefix $stage --config Release | Out-Null
if ($LASTEXITCODE) { throw 'cmake --install failed: build Release first.' }

$instExe = Join-Path $repo 'build\installer\Release\LuzInstaller.exe'
if (-not (Test-Path $instExe)) { throw 'Missing build\installer\Release\LuzInstaller.exe: build Release first.' }
Copy-Item $instExe (Join-Path $dist "LuzInstaller-v$Version-win64.exe")

function New-ComponentZip([string]$zipName, [scriptblock]$populate) {
    $tmp = Join-Path $dist ('pkg-' + [IO.Path]::GetFileNameWithoutExtension($zipName))
    New-Item -ItemType Directory -Force $tmp | Out-Null
    & $populate $tmp
    Compress-Archive -Path (Join-Path $tmp '*') -DestinationPath (Join-Path $dist $zipName)
    Remove-Item -Recurse -Force $tmp
}

# Individual component zips for Luz Installer / Updater.
New-ComponentZip "LuzHook-v$Version-win64.zip" {
    param($d)
    New-Item -ItemType Directory -Force (Join-Path $d 'mods\Luz') | Out-Null
    Copy-Item (Join-Path $stage 'mods\LuzHook.dll') (Join-Path $d 'mods')
    Copy-Item (Join-Path $stage 'mods\Luz\LuzHook.luz.json') (Join-Path $d 'mods\Luz')
    Copy-Item (Join-Path $repo 'LICENSE'), (Join-Path $repo 'NOTICE.md') $d
}
New-ComponentZip "Luz-v$Version-win64.zip" {
    param($d)
    New-Item -ItemType Directory -Force (Join-Path $d 'mods\Luz\previews') | Out-Null
    Copy-Item (Join-Path $stage 'mods\Luz\Luz.asi') (Join-Path $d 'mods\Luz')
    if (Test-Path (Join-Path $stage 'mods\Luz\previews\park.jpg')) {
        Copy-Item (Join-Path $stage 'mods\Luz\previews\park.jpg') (Join-Path $d 'mods\Luz\previews')
    }
}
New-ComponentZip "LuzMenu-v$Version-win64.zip" {
    param($d)
    New-Item -ItemType Directory -Force (Join-Path $d 'mods\Luz') | Out-Null
    Copy-Item (Join-Path $stage 'mods\Luz\LuzMenu.asi') (Join-Path $d 'mods\Luz')
    Copy-Item (Join-Path $stage 'mods\Luz\LuzMenu.luz.json') (Join-Path $d 'mods\Luz')
}

# The whole manual package.
$full = Join-Path $dist "Luz-v$Version-windows-x64.zip"
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $full

# The SDK.
$sdk = Join-Path $dist 'sdk'
New-Item -ItemType Directory -Force (Join-Path $sdk 'examples') | Out-Null
Copy-Item (Join-Path $stage 'mods\LuzHook.dll') $sdk
Copy-Item -Recurse (Join-Path $stage 'SDK') $sdk
Copy-Item (Join-Path $repo 'luz\manifests\luz.schema.json') (Join-Path $sdk 'SDK')
Copy-Item (Join-Path $repo 'examples\NightCruise.luz.json') (Join-Path $sdk 'examples')
Copy-Item (Join-Path $repo 'docs\plugins.md'), (Join-Path $repo 'LICENSE'), (Join-Path $repo 'NOTICE.md') $sdk
Compress-Archive -Path (Join-Path $sdk '*') -DestinationPath (Join-Path $dist "LuzHook-v$Version-sdk.zip")

# The parts alone.
Copy-Item (Join-Path $stage 'mods\Luz\Luz.asi'), (Join-Path $stage 'mods\Luz\LuzMenu.asi') $dist

Remove-Item -Recurse -Force $stage, $sdk
$sums = Get-ChildItem $dist -File | Sort-Object Name | ForEach-Object {
    '{0}  {1}' -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower(), $_.Name
}
[IO.File]::WriteAllLines((Join-Path $dist 'SHA256SUMS.txt'), [string[]]$sums)
Get-ChildItem $dist -File | ForEach-Object { '{0,-38} {1,10:N0} bytes' -f $_.Name, $_.Length }
