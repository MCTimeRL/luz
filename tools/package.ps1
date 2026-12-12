# Makes a release's downloads in dist\ from a Release build (cmake --build build --config Release):
#   Luz-v<version>-windows-x64.zip   everything a player needs: mods\ (LuzHook.dll, Luz\), SDK\, install.ps1, docs
#   LuzHook-v<version>-sdk.zip       for plugin authors: LuzHook.dll, SDK\ (headers, import library), the manifest schema,
#                                    an example manifest, the plugin guide
#   Luz.asi, LuzMenu.asi             one part alone, for updating it (only with LuzHook of the same version)
#   SHA256SUMS.txt
#   powershell -ExecutionPolicy Bypass -File tools\package.ps1 [-Version 1.0.0]
param([string]$Version = '1.0.0')
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
    $cmake = 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
}
$dist = Join-Path $repo 'dist'
if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
$stage = Join-Path $dist 'stage'
& $cmake --install (Join-Path $repo 'build') --prefix $stage --config Release | Out-Null
if ($LASTEXITCODE) { throw 'cmake --install failed: build Release first.' }

# The whole package.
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
Get-ChildItem $dist -File | ForEach-Object { '{0,-34} {1,10:N0} bytes' -f $_.Name, $_.Length }
