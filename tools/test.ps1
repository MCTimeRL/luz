# Every check that needs no game, as CI runs them, after a build (cmake --build build --config Release):
#   powershell -ExecutionPolicy Bypass -File tools\test.ps1
# One line per check, the output of a failed one below it; exit code 1 when any failed. The screen tests write their
# pictures to %TEMP%\luz-shots (look at them after a change to Luz or LuzMenu).
$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent $PSScriptRoot
$bin = Join-Path $root 'build\Release'
$luz = Join-Path $root 'build\luz\Release'
$inst = Join-Path $root 'build\installer\Release'
$shots = Join-Path $env:TEMP 'luz-shots'
New-Item -ItemType Directory -Force $shots | Out-Null
$bg = Join-Path $root 'luz\docs\luz-ingame-render.png'
$failed = @()

function Invoke-Check([string]$name, [scriptblock]$run) {
    Push-Location $root
    try {
        $out = & $run 2>&1 | Out-String
        $ok = $LASTEXITCODE -eq 0
    } catch {
        $out = $_.ToString()
        $ok = $false
    }
    Pop-Location
    Write-Output ('{0,-6} {1}' -f ($(if ($ok) { 'pass' } else { 'FAIL' }), $name))
    if (-not $ok) { $script:failed += $name; Write-Output $out }
}

# LuzHook: console parser, tracer and fault cutoff, key blocking; plugin loading from mods\Luz and hot reload; overlay.
Invoke-Check 'selftest' { & "$bin\selftest.exe" }
Invoke-Check 'reloadtest' { & "$bin\reloadtest.exe" "$bin\testplugin.asi" }
Invoke-Check 'overlaytest' { & "$bin\overlaytest.exe" $bg (Join-Path $shots 'overlay.png') }
# Luz and LuzMenu: core (mods, manifests, settings files, profiles, safe start), and both cards drawn off screen.
Invoke-Check 'coretest' { & "$luz\coretest.exe" }
Invoke-Check 'uishot (Luz)' { & "$luz\uishot.exe" $bg (Join-Path $shots 'luz') de }
Invoke-Check 'menushot (LuzMenu)' { & "$luz\menushot.exe" $bg (Join-Path $shots 'menu') de }
# Luz Installer: detection, dependency resolver, SHA-256, miniz zip, E2E install/update/uninstall, IPC, and GUI screenshots.
Invoke-Check 'installertest' { & "$inst\installertest.exe" }
Invoke-Check 'installershot' { & "$inst\installershot.exe" (Join-Path $shots 'installer') }
# Every manifest is valid JSON.
Invoke-Check 'manifests' {
    Get-ChildItem (Join-Path $root 'luz\manifests') -Filter *.json | ForEach-Object {
        python -I -c "import json,sys; json.load(open(sys.argv[1], encoding='utf-8'))" $_.FullName
        if ($LASTEXITCODE -ne 0) { throw "bad JSON: $($_.Name)" }
    }
}

if ($failed.Count) {
    Write-Output "FAILED: $($failed -join ', ')"
    exit 1
}
Write-Output 'all passed'
