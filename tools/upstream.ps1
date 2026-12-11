# What ViceHook has done since LuzHook last looked, in the parts LuzHook kept:
#   powershell -ExecutionPolicy Bypass -File tools\upstream.ps1            list the commits and the files they touch
#   powershell -ExecutionPolicy Bypass -File tools\upstream.ps1 -Seen      mark everything listed as looked at
# The last commit looked at is in tools\upstream-seen.txt. Taking one over: git cherry-pick -n <sha>, then
# python -I tools\port_upstream.py, build, tools\test.ps1 (docs\workflow.md, "Upstream").
param([switch]$Seen)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    if (-not (git remote | Select-String -SimpleMatch -Quiet 'upstream')) {
        git remote add upstream https://github.com/0x000NULL/vicehook.git
    }
    git fetch -q upstream
    $seenFile = Join-Path $PSScriptRoot 'upstream-seen.txt'
    $since = (Get-Content $seenFile -ErrorAction SilentlyContinue | Where-Object { $_ -match '^[0-9a-f]{7,40}$' } | Select-Object -Last 1)
    if (-not $since) { $since = '38267c1' }
    # The parts LuzHook kept; the rest (menu/, Lua, installer, release) only matters when it is a fix to port by hand.
    $kept = @('src', 'sdk', 'data', 'tests/selftest.cpp', 'tests/reloadtest.cpp', 'tests/overlaytest.cpp',
              'tests/testplugin.cpp', 'tests/spawnlab.cpp', 'tools/gen_natives.py', 'tools/spawnlist.py',
              'tools/weaponlist.py', 'tools/storylist.py', 'tools/landmarks.py', 'tools/perflist.py', 'docs',
              'menu/spawnlist.h', 'menu/weaponlist.h', 'menu/places.h', 'menu/landmarks.h', 'menu/storylist.h',
              'menu/perflist.h', 'menu/menu.cpp')
    $heads = git for-each-ref --format='%(refname:short)' refs/remotes/upstream
    $newest = $null
    foreach ($h in $heads) {
        $log = git log --reverse --format='%h %ad %s' --date=short "$since..$h" -- @kept
        if (-not $log) { continue }
        Write-Output "== $h"
        foreach ($line in $log) {
            Write-Output $line
            $sha = $line.Split(' ')[0]
            git show --stat --format= $sha -- @kept | Select-Object -SkipLast 1 | ForEach-Object { Write-Output "      $_" }
        }
        $newest = git rev-parse --short $h
    }
    if (-not $newest) { Write-Output "nothing new since $since" }
    if ($Seen -and $newest) {
        Add-Content $seenFile $newest
        Write-Output "marked as looked at: $newest"
    }
} finally {
    Pop-Location
}
