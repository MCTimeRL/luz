# Renders the previews with the real renderer (uishot, menushot from build\luz\Release) over the in-game screenshots
# in brand\shots: Luz over the street, LuzMenu over the park, the HUD over the Coquette. Output: build\brand\proof.
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$bin = Join-Path $repo 'build\luz\Release'
python -I (Join-Path $PSScriptRoot 'backgrounds.py') | Out-Null
$bg = Join-Path $repo 'build\brand\bg'
$out = (New-Item -ItemType Directory -Force (Join-Path $repo 'build\brand\proof')).FullName
$env:TEMP = (New-Item -ItemType Directory -Force (Join-Path $out 'sandbox')).FullName
$env:TMP = $env:TEMP
$runs = @(
    @{ exe = 'uishot';   bg = 'ingame-1-street-1440.png';    name = 'luz' },
    @{ exe = 'menushot'; bg = 'ingame-2-park-car-1440.png';  name = 'menu' },
    @{ exe = 'menushot'; bg = 'ingame-3-coquette-1440.png';  name = 'drive' }
)
foreach ($lang in 'en', 'de') {
    foreach ($r in $runs) {
        & (Join-Path $bin "$($r.exe).exe") (Join-Path $bg $r.bg) (Join-Path $out "$lang-$($r.name)") $lang | Out-Null
        Write-Host "$lang $($r.name): exit $LASTEXITCODE"
    }
}
