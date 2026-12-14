"""Creates or updates a GitHub release (draft or published pre-release) for acuteflower/luz.

    python tools\\release.py 1.0.0-rc.3 [--publish] [--prerelease]

The token comes from git's credential helper for acuteflower and is never written anywhere.
"""
import argparse
import hashlib
import json
import os
import subprocess
import urllib.error
import urllib.request
from pathlib import Path

REPO = '/repos/acuteflower/luz'
repo = Path(__file__).resolve().parents[1]
dist = repo / 'dist'


def token():
    ask = b'protocol=https\nhost=github.com\nusername=acuteflower\n\n'
    out = subprocess.run(['git', 'credential', 'fill'], input=ask, stdout=subprocess.PIPE, check=True,
                         env={**os.environ, 'GIT_TERMINAL_PROMPT': '0', 'GCM_INTERACTIVE': 'never'}).stdout
    return dict(l.split(b'=', 1) for l in out.splitlines() if b'=' in l)[b'password'].decode()


TOKEN = token()


def api(path, method='GET', data=None, upload=None):
    if not (path == '/user' or path == REPO or path.startswith(REPO + '/')):
        raise ValueError(path)
    headers = {'Authorization': 'Bearer ' + TOKEN, 'Accept': 'application/vnd.github+json',
               'User-Agent': 'luz-release', 'X-GitHub-Api-Version': '2022-11-28'}
    base = 'https://api.github.com'
    if upload is not None:
        base, data = 'https://uploads.github.com', upload
        headers['Content-Type'] = 'application/octet-stream'
    elif data is not None:
        data = json.dumps(data).encode()
        headers['Content-Type'] = 'application/json'
    try:
        with urllib.request.urlopen(urllib.request.Request(base + path, data, headers, method=method), timeout=180) as r:
            body = r.read()
            return json.loads(body) if body else {}
    except urllib.error.HTTPError as e:
        raise SystemExit(f'{method} {path}: {e.code} {e.read().decode()[:400]}')


def head():
    return subprocess.run(['git', 'rev-parse', 'origin/main'], cwd=repo, capture_output=True, text=True, check=True).stdout.strip()


def main():
    p = argparse.ArgumentParser()
    p.add_argument('version', nargs='?', default='1.0.0-rc.3')
    p.add_argument('--publish', action='store_true', help='Publish instead of draft')
    p.add_argument('--prerelease', action='store_true', help='Mark as pre-release')
    args = p.parse_args()

    version = args.version
    tag = 'v' + version
    is_pre = args.prerelease or ('-' in version)

    inst = f'LuzInstaller-v{version}-win64.exe'
    hook = f'LuzHook-v{version}-win64.zip'
    luz = f'Luz-v{version}-win64.zip'
    menu = f'LuzMenu-v{version}-win64.zip'
    full = f'Luz-v{version}-windows-x64.zip'
    sdk = f'LuzHook-v{version}-sdk.zip'
    files = [dist / n for n in (inst, hook, luz, menu, full, sdk, 'Luz.asi', 'LuzMenu.asi', 'SHA256SUMS.txt')]
    missing = [f.name for f in files if not f.exists()]
    if missing:
        raise SystemExit(f'Missing in dist: {missing}. Run tools\\package.ps1 -Version {version} first.')

    if api('/user')['login'].lower() != 'acuteflower':
        raise SystemExit('git credentials are not acuteflower\'s')

    inst_sha = hashlib.sha256((dist / inst).read_bytes()).hexdigest()
    notes = f'''**Windows x64 · GTA VI offline story mode (VODKA) · English & Deutsch**

![Luz](https://raw.githubusercontent.com/acuteflower/luz/{head()}/docs/brand/hero-luz.png)

## Downloads

| File | Description |
|---|---|
| **`{inst}`** | **Recommended:** Native Luz Installer & Updater. Auto-detects VODKA, creates `mods\\`, resolves dependencies, installs/updates **LuzHook**, **Luz**, **LuzMenu** & **[LuzLink](https://github.com/acuteflower/luzlink)**, with in-game update notifications and live hot-reload. |
| `{full}` | Manual all-in-one ZIP: LuzHook, Luz (F3), LuzMenu (F2), SDK and `install.ps1`. |
| `{hook}` · `{luz}` · `{menu}` | Individual component packages used by Luz Installer (SHA-256 verified). |
| `{sdk}` | For writing plugins: `LuzHook.dll`, SDK headers & import library, manifest schema, example. |
| `SHA256SUMS.txt` | SHA-256 checksums for every file above. |

## Quick Install (Recommended)

1. Run **`{inst}`** — it detects your VODKA & GTA VI folders automatically and installs itself to `%LOCALAPPDATA%\\Luz\\`.
2. Pick the components you want (LuzHook is installed automatically as required base; LuzLink co-op is optional) and click **Install**.
3. Start story mode: **F3** opens Luz (with built-in **Updates** tab), **F2** opens LuzMenu, **F4** opens LuzLink.

## Deutsch

**`{inst}`** herunterladen und starten — erkennt VODKA & GTA VI automatisch, legt fehlende `mods`-Ordner an, installiert/aktualisiert LuzHook, Luz (F3), LuzMenu (F2) und optional LuzLink (F4) und lädt Plugin-Updates live per Hot-Reload ins laufende Spiel. [Anleitung](https://github.com/acuteflower/luz/blob/main/README.de.md)

SHA-256 (`{inst}`): `{inst_sha}`

[What changed](https://github.com/acuteflower/luz/blob/main/CHANGELOG.md) · [LuzLink Co-op](https://github.com/acuteflower/luzlink) · [Credits](https://github.com/acuteflower/luz/blob/main/NOTICE.md)

Independent fan project for offline story mode. Not affiliated with Rockstar Games or Take-Two Interactive.'''

    release = next((r for r in api(REPO + '/releases') if r['tag_name'] == tag), None)
    fields = dict(tag_name=tag, target_commitish=head(), name=f'Luz {version}', body=notes,
                  draft=not args.publish, prerelease=is_pre)
    if release:
        release = api(f'{REPO}/releases/{release["id"]}', 'PATCH', fields)
    else:
        release = api(REPO + '/releases', 'POST', fields)

    have = {a['name']: a for a in release.get('assets', [])}
    for name, asset in have.items():
        if name not in {f.name for f in files}:
            api(f'{REPO}/releases/assets/{asset["id"]}', 'DELETE')
            print('removed', name)
    for f in files:
        if f.name in have:
            api(f'{REPO}/releases/assets/{have[f.name]["id"]}', 'DELETE')
        api(f'{REPO}/releases/{release["id"]}/assets?name={f.name}', 'POST', upload=f.read_bytes())
        print('uploaded', f.name)
    print('published' if args.publish else 'draft', release['html_url'])


if __name__ == '__main__':
    main()
