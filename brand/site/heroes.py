"""Hero banners and social previews for the three repositories: an in-game screenshot, the neon wordmark
(brand\\luz-wordmark-clear.svg) and the part's name, rendered by Edge. Output: build\\brand\\proof\\hero-*.png."""
import subprocess
import sys
from pathlib import Path

repo = Path(__file__).resolve().parents[2]
shots = repo / 'brand/shots'
mark = repo / 'brand/luz-wordmark-clear.svg'
edge = r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
out = repo / 'build/brand/proof'

parts = {
    'luzlink': dict(bg='ingame-3-coquette.jpg', pos='60% 48%', suffix='link', mode='Windows x64', color='#ff8fbd',
                    line='Two-player story co-op', chips=['F4 &nbsp;LuzLink', 'LAN', 'Peer-to-peer']),
    'luz': dict(bg='ingame-1-street.jpg', pos='30% 30%', suffix='', color='#ff8fbd',
                line='Mod manager &nbsp;·&nbsp; Trainer &nbsp;·&nbsp; HUD', chips=['F3 &nbsp;Luz', 'F2 &nbsp;LuzMenu', 'LuzHook']),
    'luzmenu': dict(bg='ingame-4-live-hud.jpg', pos='60% 40%', suffix='menu', color='#ffc98a',
                    line='Trainer &nbsp;·&nbsp; Driving HUD', chips=['F2 &nbsp;Open', 'Speedometer', 'Player']),
    'luzhook': dict(bg='ingame-2-park-car.jpg', pos='50% 55%', suffix='hook', color='#78eddc',
                    line='Runtime &nbsp;·&nbsp; C++ SDK &nbsp;·&nbsp; Dev tools', chips=['Plugins', 'Natives', 'Crash reports']),
}


def html(p, w, h):
    big = h / 600
    chips = ''.join(f'<span>{c}</span>' for c in p['chips'])
    suffix = f'<b style="color:{p["color"]};text-shadow:0 0 {18*big:.0f}px {p["color"]}88">{p["suffix"]}</b>' if p['suffix'] else ''
    return f'''<!doctype html><html><head><meta charset="utf-8"><style>
html,body{{margin:0;width:{w}px;height:{h}px;overflow:hidden;background:#100e21}}
.bg{{position:absolute;inset:0;background:url("file:///{(shots / p['bg']).as_posix()}") {p['pos']}/cover}}
.shade{{position:absolute;inset:0;background:linear-gradient(90deg,#100e21f2 0%,#100e21d0 34%,#100e2160 58%,#100e2100 78%),
 linear-gradient(0deg,#100e21c0 0%,#100e2100 35%)}}
.box{{position:absolute;left:{70*big:.0f}px;top:{72*big:.0f}px;color:#fff7fa;font-family:Bahnschrift,"Segoe UI",sans-serif}}
.mark{{display:flex;align-items:flex-end;gap:{6*big:.0f}px}}
.mark img{{width:{560*big:.0f}px;margin:{-60*big:.0f}px 0 {-58*big:.0f}px {-50*big:.0f}px}}
.mark b{{font-weight:600;font-stretch:condensed;font-size:{80*big:.0f}px;letter-spacing:.03em;margin:0 0 {-19*big:.0f}px {-52*big:.0f}px}}
.line{{margin-top:{26*big:.0f}px;font-size:{34*big:.0f}px;font-weight:600;font-stretch:condensed;letter-spacing:.14em;text-transform:uppercase}}
.sub{{margin-top:{8*big:.0f}px;font:{22*big:.0f}px "Segoe UI",sans-serif;color:#d8d2ea}}
.chips{{margin-top:{30*big:.0f}px;display:flex;gap:{12*big:.0f}px}}
.chips span{{font-size:{21*big:.0f}px;font-weight:600;letter-spacing:.06em;padding:{8*big:.0f}px {16*big:.0f}px;border-radius:{12*big:.0f}px;
 background:#ffffff14;border:1px solid #ffffff30;backdrop-filter:blur(6px)}}
.bar{{position:absolute;left:0;right:0;bottom:0;height:{7*big:.0f}px;background:linear-gradient(90deg,#ff5aa3,#ff8f8a 55%,#5ee7dd)}}
</style></head><body><div class="bg"></div><div class="shade"></div>
<div class="box"><div class="mark"><img src="file:///{mark.as_posix()}">{suffix}</div>
<div class="line">{p['line']}</div><div class="sub">for GTA VI story mode on PC &nbsp;·&nbsp; {p.get("mode", "offline only")}</div>
<div class="chips">{chips}</div></div><div class="bar"></div></body></html>'''


out.mkdir(exist_ok=True, parents=True)
for name, p in parts.items():
    if len(sys.argv)>1 and name not in sys.argv[1:]:
        continue
    for kind, (w, h) in {'hero': (1600, 600), 'social': (1280, 640)}.items():
        page = out / f'{kind}-{name}.html'
        page.write_text(html(p, w, h), encoding='utf-8')
        png = out / f'{kind}-{name}.png'
        subprocess.run([edge, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--allow-file-access-from-files',
                        f'--user-data-dir={out / "edge-profile"}', '--no-first-run', f'--window-size={w},{h}', f'--screenshot={png}', page.as_uri()], capture_output=True, timeout=60)
        print(png.name, png.exists())
