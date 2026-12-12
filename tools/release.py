"""Puts dist\\ (tools\\package.ps1) on GitHub as a DRAFT release of acuteflower/luz, tag v<version> on the pushed main.

    python tools\\release.py [1.0.0]

Only acuteflower/luz, only drafts: publishing stays a click on GitHub. The token comes from git's credential helper
(the one git push uses) and is never written anywhere. Running it again uploads changed files, removes others and updates the notes.
"""
import json
import os
import subprocess
import sys
import urllib.error
import urllib.request
from pathlib import Path

REPO = '/repos/acuteflower/luz'
repo = Path(__file__).resolve().parents[1]
dist = repo / 'dist'
version = sys.argv[1] if len(sys.argv) > 1 else '1.0.0'
tag = 'v' + version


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
        with urllib.request.urlopen(urllib.request.Request(base + path, data, headers, method=method), timeout=120) as r:
            body = r.read()
            return json.loads(body) if body else {}
    except urllib.error.HTTPError as e:
        raise SystemExit(f'{method} {path}: {e.code} {e.read().decode()[:400]}')


def head():
    return subprocess.run(['git', 'rev-parse', 'origin/main'], cwd=repo, capture_output=True, text=True, check=True).stdout.strip()


full, sdk = f'Luz-v{version}-windows-x64.zip', f'LuzHook-v{version}-sdk.zip'
files = [dist / n for n in (full, sdk, 'Luz.asi', 'LuzMenu.asi', 'SHA256SUMS.txt')]
missing = [f.name for f in files if not f.exists()]
if missing:
    raise SystemExit(f'Missing in dist: {missing}. Run tools\\package.ps1 first.')

notes = f'''**Windows x64 · GTA VI offline story mode · English & Deutsch**

![Luz](https://raw.githubusercontent.com/acuteflower/luz/{head()}/docs/brand/hero-luz.png)

## Downloads

| | |
|---|---|
| **`{full}`** | **Everything, take this one:** LuzHook, Luz (F3), LuzMenu (F2), the SDK and `install.ps1`. |
| `{sdk}` | For writing plugins: LuzHook.dll, SDK headers and import library, manifest schema, an example. |
| `Luz.asi` · `LuzMenu.asi` | One part alone, to update it in `mods\\Luz`. Only with LuzHook {version}. |
| `SHA256SUMS.txt` | Checksums of the files above. |

## Install

1. Close the game. Unpack `{full}`.
2. In that folder: `powershell -ExecutionPolicy Bypass -File install.ps1 -Mods "<layer>\\mods"`
   ([every layer's mods folder](https://github.com/acuteflower/luz#install)). It moves anything it replaces aside.
3. Start story mode: F3 opens Luz, F2 LuzMenu.

## Deutsch

`{full}` ist das ganze Paket, nimm dieses. Spiel schließen, entpacken, `install.ps1 -Mods "<Layer>\\mods"` ausführen,
im Storymodus F3 (Luz) und F2 (LuzMenu) drücken. [Anleitung](https://github.com/acuteflower/luz/blob/main/README.de.md)

[What changed](https://github.com/acuteflower/luz/blob/main/CHANGELOG.md) · [Report a problem](https://github.com/acuteflower/luz/issues/new/choose) · [Credits](https://github.com/acuteflower/luz/blob/main/NOTICE.md)

Independent fan project for offline story mode. Not affiliated with Rockstar Games or Take-Two Interactive.'''

if api('/user')['login'].lower() != 'acuteflower':
    raise SystemExit('git credentials are not acuteflower\'s')
release = next((r for r in api(REPO + '/releases') if r['tag_name'] == tag), None)
if release and not release['draft']:
    raise SystemExit(f'{tag} is already published: {release["html_url"]}')
fields = dict(tag_name=tag, target_commitish=head(), name=f'Luz {version}', body=notes, draft=True)
release = api(f'{REPO}/releases/{release["id"]}', 'PATCH', fields) if release else api(REPO + '/releases', 'POST', fields)
have = {a['name']: a for a in release['assets']}
for name, asset in have.items():  # left from an older draft
    if name not in {f.name for f in files}:
        api(f'{REPO}/releases/assets/{asset["id"]}', 'DELETE')
        print('removed', name)
for f in files:
    if f.name in have and have[f.name]['size'] == f.stat().st_size:
        continue
    if f.name in have:
        api(f'{REPO}/releases/assets/{have[f.name]["id"]}', 'DELETE')
    api(f'{REPO}/releases/{release["id"]}/assets?name={f.name}', 'POST', upload=f.read_bytes())
    print('uploaded', f.name)
print('draft', release['html_url'])
