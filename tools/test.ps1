# Every offline check CI runs, on this machine, after a build (cmake --build build --config Release).
#   powershell -ExecutionPolicy Bypass -File tools\test.ps1
# Prints one line per check and the failures at the end; exit code 1 when any failed.
$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent $PSScriptRoot
$bin = Join-Path $root 'build\Release'
$failed = @()

function Invoke-Check([string]$name, [string]$dir, [scriptblock]$run) {
    Push-Location (Join-Path $root $dir)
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

Invoke-Check 'selftest' '.' { & "$bin\selftest.exe" }
Invoke-Check 'reloadtest' '.' { & "$bin\reloadtest.exe" "$bin\testplugin.asi" }
Invoke-Check 'overlaytest' '.' { & "$bin\overlaytest.exe" 'assets\social-preview.png' (Join-Path $env:TEMP 'overlay.png') }
Invoke-Check 'settingstest' '.' { & "$bin\settingstest.exe" }
Invoke-Check 'luatest' '.' { & "$bin\luatest.exe" }
Invoke-Check 'template-lua' 'template-lua' { & "$bin\lua.exe" tools/test.lua }
Invoke-Check 'garage' 'examples\garage' { & "$bin\lua.exe" tools/test.lua }
Invoke-Check 'langcheck' '.' { python tools/langcheck.py }
if (Test-Path "$bin\coretest.exe") { Invoke-Check 'luz coretest' '.' { & "$bin\coretest.exe" } }

if ($failed.Count) {
    Write-Output "FAILED: $($failed -join ', ')"
    exit 1
}
Write-Output 'all passed'
