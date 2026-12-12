# Runs an in-game test: tests\ingame\NAME.run goes to mods\Luz\dev\LuzConsole.run (LuzHook runs it as soon as it
# changes), then this waits for "DONE NAME" in LuzTest.log and shows the test's lines. Exit code 0 when it passed,
# 1 when a check failed, 2 when the game did not answer in time.
#
#   tools\ingame.ps1 basics
#   tools\ingame.ps1 tests\ingame\luzmenu-keys.run -Mods "D:\...\mods" -Timeout 120
#   tools\ingame.ps1 -All
#
# Needs dev mode (mods\Luz\settings\LuzHook.ini: dev=1) and the game running in story mode.
param(
    [string]$Test,
    [string]$Mods = $env:LUZ_MODS,
    [int]$Timeout = 60,
    [switch]$All
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
if (-not $Mods) { $Mods = Join-Path $env:LOCALAPPDATA 'AmericasLauncher\sources\vodka\target\release\mods' }
$dev = Join-Path $Mods 'Luz\dev'
if (-not (Test-Path (Join-Path $Mods 'LuzHook.dll'))) { Write-Error "no LuzHook.dll in $Mods (-Mods or LUZ_MODS)"; exit 2 }
New-Item -ItemType Directory -Force $dev | Out-Null
$log = Join-Path $dev 'LuzTest.log'

function Invoke-One([string]$path) {
    $name = $null
    foreach ($l in Get-Content $path) { if ($l -match '^\s*test\s+(\S+)\s*$' -and $Matches[1] -ne 'end') { $name = $Matches[1]; break } }
    if (-not $name) { Write-Host "$path has no 'test NAME' line" -ForegroundColor Red; return 2 }
    $start = if (Test-Path $log) { (Get-Item $log).Length } else { 0 }
    $run = Join-Path $dev 'LuzConsole.run'
    if ((Test-Path $run) -and -not (Select-String -Path $run -Pattern '^\s*test\s+' -Quiet)) {
        Copy-Item $run "$run.bak" -Force  # the user's own script, not a test: kept beside it
        Write-Host "your LuzConsole.run is kept as LuzConsole.run.bak" -ForegroundColor DarkGray
    }
    Copy-Item $path $run -Force
    (Get-Item (Join-Path $dev 'LuzConsole.run')).LastWriteTime = Get-Date  # a copy keeps the old time: make it new
    Write-Host "running $name ..." -ForegroundColor Cyan
    $deadline = (Get-Date).AddSeconds($Timeout)
    $text = ''
    while ((Get-Date) -lt $deadline) {
        Start-Sleep -Milliseconds 500
        if (-not (Test-Path $log)) { continue }
        $fs = [IO.File]::Open($log, 'Open', 'Read', 'ReadWrite')
        try {
            [void]$fs.Seek($start, 'Begin')
            $text = (New-Object IO.StreamReader($fs)).ReadToEnd()
        } finally { $fs.Dispose() }
        if ($text -match "DONE $([regex]::Escape($name))\b") { break }
    }
    foreach ($l in ($text -split "`r?`n")) {
        if (-not $l) { continue }
        $c = if ($l -match '\] (FAIL|TEST .*FAILED)') { 'Red' } elseif ($l -match '\] (PASS|TEST .*PASSED)') { 'Green' } else { 'Gray' }
        Write-Host $l -ForegroundColor $c
    }
    if ($text -notmatch "DONE $([regex]::Escape($name))\b") {
        Write-Host "no answer from the game in $Timeout s: is it running, in dev mode, with LuzHook loaded? (LuzConsole.log)" -ForegroundColor Yellow
        return 2
    }
    if ($text -match "TEST $([regex]::Escape($name)): .* FAILED") { return 1 }
    return 0
}

$paths = @()
if ($All) { $paths = Get-ChildItem (Join-Path $repo 'tests\ingame\*.run') | ForEach-Object FullName }
elseif ($Test) {
    $paths = @(if (Test-Path $Test) { (Resolve-Path $Test).Path } else { Join-Path $repo "tests\ingame\$Test.run" })
} else { Write-Host 'tools\ingame.ps1 NAME | PATH | -All'; Get-ChildItem (Join-Path $repo 'tests\ingame\*.run') | ForEach-Object { '  ' + $_.BaseName }; exit 2 }

$worst = 0
foreach ($p in $paths) {
    if (-not (Test-Path $p)) { Write-Host "no test $p" -ForegroundColor Red; $worst = 2; continue }
    $r = Invoke-One $p
    if ($r -gt $worst) { $worst = $r }
}
exit $worst
