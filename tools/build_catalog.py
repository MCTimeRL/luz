"""Builds docs/catalog.json from packaged dist/ artifacts of acuteflower/luz and acuteflower/luzlink.

    python tools\\build_catalog.py --luz-version 1.0.0-rc.3 --luzlink-version 0.18.1
"""
import argparse
import datetime
import hashlib
import json
from pathlib import Path


def file_meta(path: Path):
    if not path.exists():
        raise SystemExit(f'Missing artifact: {path}')
    data = path.read_bytes()
    return hashlib.sha256(data).hexdigest(), len(data)


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--luz-version', default='1.0.0-rc.3')
    p.add_argument('--luzlink-version', default='0.18.1')
    p.add_argument('--luz-dist', default=None)
    p.add_argument('--luzlink-dist', default=None)
    p.add_argument('--out', default=None)
    args = p.parse_args()

    repo = Path(__file__).resolve().parents[1]
    luz_dist = Path(args.luz_dist) if args.luz_dist else (repo / 'dist')
    link_dist = Path(args.luzlink_dist) if args.luzlink_dist else (repo.parent / 'luzlink' / 'dist')
    out_path = Path(args.out) if args.out else (repo / 'docs' / 'catalog.json')

    lv = args.luz_version
    kv = args.luzlink_version
    ltag = 'v' + lv
    ktag = 'v' + kv
    lpre = '-' in lv
    kpre = '-' in kv

    inst_sha, inst_sz = file_meta(luz_dist / f'LuzInstaller-v{lv}-win64.exe')
    hook_sha, hook_sz = file_meta(luz_dist / f'LuzHook-v{lv}-win64.zip')
    luz_sha, luz_sz = file_meta(luz_dist / f'Luz-v{lv}-win64.zip')
    menu_sha, menu_sz = file_meta(luz_dist / f'LuzMenu-v{lv}-win64.zip')
    link_sha, link_sz = file_meta(link_dist / f'LuzLink-v{kv}-component-win64.zip')

    lbase = f'https://github.com/acuteflower/luz/releases/download/{ltag}'
    lrel = f'https://github.com/acuteflower/luz/releases/tag/{ltag}'
    kbase = f'https://github.com/acuteflower/luzlink/releases/download/{ktag}'
    krel = f'https://github.com/acuteflower/luzlink/releases/tag/{ktag}'

    catalog = {
        'schema': 1,
        'generatedAt': datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ'),
        'components': [
            {
                'id': 'installer',
                'name': 'Luz Installer',
                'repo': 'acuteflower/luz',
                'summaryEn': 'Native Windows installer & updater for the Luz family (VODKA auto-detection, dependencies, live hot-reload).',
                'summaryDe': 'Nativer Windows-Installer & Updater für die Luz-Familie (VODKA-Erkennung, Abhängigkeiten, Live-Hot-Reload).',
                'installRoot': 'installer',
                'primaryFile': 'LuzInstaller.exe',
                'manifestFile': '',
                'required': False,
                'defaultSelected': False,
                'restartRequired': False,
                'releases': [{
                    'version': lv,
                    'prerelease': lpre,
                    'downloadUrl': f'{lbase}/LuzInstaller-v{lv}-win64.exe',
                    'sha256': inst_sha,
                    'size': inst_sz,
                    'releaseUrl': lrel,
                    'changelogEn': 'Initial native C++20 Direct2D Luz Installer with VODKA auto-detection, strict dependency resolution, SHA-256 verification, in-game hot-reload and automatic game restart for LuzHook updates.',
                    'changelogDe': 'Erster nativer C++20 Direct2D Luz Installer mit VODKA-Auto-Erkennung, strikter Abhängigkeitsauflösung, SHA-256-Prüfung, In-Game-Hot-Reload und automatischem Spiel-Neustart bei LuzHook-Updates.',
                    'depends': [],
                }],
            },
            {
                'id': 'luzhook',
                'name': 'LuzHook',
                'repo': 'acuteflower/luz',
                'summaryEn': 'Script hook runtime, 6,829 named natives, hot-reload shadow copies, crash reports & save backups.',
                'summaryDe': 'Script-Hook-Laufzeit, 6.829 benannte Natives, Shadow-Copy-Hot-Reload, Absturzberichte & Spielstand-Backups.',
                'installRoot': 'mods',
                'primaryFile': 'LuzHook.dll',
                'manifestFile': 'LuzHook.luz.json',
                'required': True,
                'defaultSelected': True,
                'restartRequired': True,
                'releases': [{
                    'version': lv,
                    'prerelease': lpre,
                    'downloadUrl': f'{lbase}/LuzHook-v{lv}-win64.zip',
                    'sha256': hook_sha,
                    'size': hook_sz,
                    'releaseUrl': lrel,
                    'changelogEn': 'Frame-smooth async spawns & beginGiveWeapon SDK, orphan spawn cleanup, full-table guard, outfit kits/extras, vehicle presetHash, S15 phone/cash & real GXT subtitle helpers for LuzLink 0.18.1.',
                    'changelogDe': 'Frame-glatte Async-Spawns & beginGiveWeapon-SDK, Geister-Spawn-Cleanup, Tabellen-Schutz, Outfit-Kits/Extras, Fahrzeug-presetHash, S15-Handy/Bargeld & echte GXT-Untertitel-Helfer für LuzLink 0.18.1.',
                    'depends': [],
                }],
            },
            {
                'id': 'luz',
                'name': 'Luz',
                'repo': 'acuteflower/luz',
                'summaryEn': 'In-game mod manager (F3): profiles, favourites, key conflicts, safe start & live update notifications.',
                'summaryDe': 'In-Game Mod-Manager (F3): Profile, Favoriten, Tastenkonflikte, Sicherer Start & Update-Hinweise.',
                'installRoot': 'mods/Luz',
                'primaryFile': 'Luz.asi',
                'manifestFile': '',
                'required': False,
                'defaultSelected': True,
                'restartRequired': False,
                'releases': [{
                    'version': lv,
                    'prerelease': lpre,
                    'downloadUrl': f'{lbase}/Luz-v{lv}-win64.zip',
                    'sha256': luz_sha,
                    'size': luz_sz,
                    'releaseUrl': lrel,
                    'changelogEn': 'Glass mod manager with profiles, safe start, notification history, and new async update check with toast, mod badges, Updates tab, and 1-click Luz Installer launch.',
                    'changelogDe': 'Glass-Mod-Manager mit Profilen, Sicherem Start, Meldungsverlauf sowie neuer asynchroner Update-Prüfung mit Toast, Mod-Badges, Updates-Reiter und 1-Klick-Start des Luz Installers.',
                    'depends': [{'id': 'luzhook', 'minVersion': lv}],
                }],
            },
            {
                'id': 'luzmenu',
                'name': 'LuzMenu',
                'repo': 'acuteflower/luz',
                'summaryEn': 'Player & vehicle trainer, exact story cash, and customisable 6-element driving HUD (F2).',
                'summaryDe': 'Spieler- & Fahrzeug-Trainer, exaktes Bargeld und anpassbares 6-Elemente-Fahr-HUD (F2).',
                'installRoot': 'mods/Luz',
                'primaryFile': 'LuzMenu.asi',
                'manifestFile': 'LuzMenu.luz.json',
                'required': False,
                'defaultSelected': True,
                'restartRequired': False,
                'releases': [{
                    'version': lv,
                    'prerelease': lpre,
                    'downloadUrl': f'{lbase}/LuzMenu-v{lv}-win64.zip',
                    'sha256': menu_sha,
                    'size': menu_sz,
                    'releaseUrl': lrel,
                    'changelogEn': 'Player controls, Vehicle tab (spawning, looks, performance parts, cruise control, nitro), exact cash to the dollar, and 6 opt-in HUD widgets.',
                    'changelogDe': 'Spieler-Steuerung, Fahrzeug-Tab (Spawning, Optik, Tuning, Tempomat, Nitro), Bargeld auf den Dollar genau und 6 zuschaltbare HUD-Anzeigen.',
                    'depends': [{'id': 'luzhook', 'minVersion': lv}],
                }],
            },
            {
                'id': 'luzlink',
                'name': 'LuzLink',
                'repo': 'acuteflower/luzlink',
                'summaryEn': 'Two-player story co-op (Jason & Lucia) over an encrypted P2P UDP channel (F4).',
                'summaryDe': '2-Spieler-Koop (Jason & Lucia) über verschlüsselten Peer-to-Peer-UDP-Kanal (F4).',
                'installRoot': 'mods/Luz',
                'primaryFile': 'LuzLink.asi',
                'manifestFile': 'LuzLink.luz.json',
                'required': False,
                'defaultSelected': False,
                'restartRequired': False,
                'releases': [{
                    'version': kv,
                    'prerelease': kpre,
                    'downloadUrl': f'{kbase}/LuzLink-v{kv}-component-win64.zip',
                    'sha256': link_sha,
                    'size': link_sz,
                    'releaseUrl': krel,
                    'changelogEn': 'Frame-smooth multi-tick async spawns & beginGiveWeapon (zero traffic/swap spawn hitches), outfit/hair/nails & vehicle preset parity, 32 world blips, character voice + real GXT subtitles, held props, smooth walk & S15 PhoneTrade. Requires LuzHook 1.0.0-rc.3.',
                    'changelogDe': 'Frame-glatte Multi-Tick-Async-Spawns & beginGiveWeapon (keine Spawn-Ruckler), Outfit/Haare/Nägel & Fahrzeug-Presets, 32 Welt-Blips, Charakterstimmen + echte GXT-Untertitel, Hand-Props, flüssiges Gehen & S15-Handy-Tausch. Erfordert LuzHook 1.0.0-rc.3.',
                    'depends': [{'id': 'luzhook', 'minVersion': lv}],
                }],
            },
        ],
    }

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(catalog, indent=2, ensure_ascii=False) + '\n', encoding='utf-8', newline='\n')
    print(f'Wrote {out_path} ({len(catalog["components"])} components)')


if __name__ == '__main__':
    main()
