"""The Luz repository's website and README, English and German, from one place.

One repository, acuteflower/luz, holds the whole family. Its website has a home page (what Luz is, the downloads,
installing, safety, modding, questions) and a page each for LuzMenu and LuzHook; the README follows the home page.

    powershell -File brand\\site\\shots.ps1   previews by the real renderer over brand\\shots (needs a build)
    python brand\\site\\heroes.py             banners and the social preview (Edge)
    python brand\\site\\site.py               docs\\*.html, docs\\brand\\, README.md, README.de.md
"""
from html import escape
from pathlib import Path
import re
import shutil

from PIL import Image

here = Path(__file__).resolve().parent
repo = here.parents[1]
proof = repo / 'build/brand/proof'
shots = repo / 'brand/shots'
names = {'luz': 'Luz', 'luzmenu': 'LuzMenu', 'luzhook': 'LuzHook'}
colors = {'luz': '#ff8fbd', 'luzmenu': '#ffc98a', 'luzhook': '#78eddc', 'luzlink': '#b997ff'}
files = {'luz': ('index.html', 'de.html'), 'luzmenu': ('luzmenu.html', 'luzmenu.de.html'),
         'luzhook': ('luzhook.html', 'luzhook.de.html')}
org, site = 'https://github.com/acuteflower/', 'https://acuteflower.github.io/luz/'
home = code = org + 'luz'
luzlink_repo = org + 'luzlink'
releases = home + '/releases'
VERSION = '1.0.0-rc.2'


def put(path, text):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text.strip() + '\n', encoding='utf-8', newline='\n')


def md_links(s):  # the texts use [label](url) and **bold** and `code`; HTML needs them too
    s = escape(s, quote=False)
    s = re.sub(r'\[([^\]]+)\]\(([^)]+)\)', r'<a href="\2">\1</a>', s)
    s = re.sub(r'\*\*([^*]+)\*\*', r'<b>\1</b>', s)
    s = s.replace('*Luz*', '<i>Luz</i>')
    return re.sub(r'`([^`]+)`', r'<code>\1</code>', s)


def href(r, de):
    return files[r][de]


# ---- Images ---------------------------------------------------------------------------------------------------------

def card(src, dest, width=876, height=1440):
    im = Image.open(proof / f'{src}.png').convert('RGB')
    im.crop((im.width - width, 0, im.width, height)).save(dest, quality=90)


def scene(src, dest, w=1600):
    im = Image.open(src).convert('RGB')
    im.resize((w, round(im.height * w / im.width)), Image.LANCZOS).save(dest, quality=88)


# The gallery of each page: (image key, preview source per language, English label and line, German).
gallery = {
    'luz': [
        ('mods', '{l}-luz-favorite', ('Luz · your mods', 'Every mod on and off with F3, favourites on top, key conflicts marked.'),
         ('Luz · deine Mods', 'Jeden Mod mit F3 ein- und ausschalten, Favoriten oben, Tastenkonflikte markiert.')),
        ('player', '{l}-menu-player', ('LuzMenu · player', 'Health, stamina, running, jumping, wanted level: sliders with the game\'s value beside yours.'),
         ('LuzMenu · Spieler', 'Gesundheit, Ausdauer, Laufen, Springen, Fahndung: Regler mit dem Spielwert neben deinem.')),
        ('hud', '{l}-drive-hud', ('LuzMenu · HUD', 'Speedometer, coordinates, frame rate, chase timer and pinned values, each on its own.'),
         ('LuzMenu · HUD', 'Tacho, Koordinaten, Bildrate, Fahndungs-Timer und angeheftete Werte, jede Anzeige einzeln.')),
        ('safe', '{l}-luz-safe', ('Safe start', 'After a crash Luz shows what changed last and undoes it with one key.'),
         ('Sicherer Start', 'Nach einem Absturz zeigt Luz die letzten Änderungen und nimmt sie mit einer Taste zurück.')),
        ('look', '{l}-luz-appearance', ('One look', 'Five skies that follow the game clock; glass, blur, neon and motion for both menus.'),
         ('Ein Look', 'Fünf Himmel, die der Spieluhr folgen; Glas, Unschärfe, Neon und Bewegung für beide Menüs.')),
    ],
    'luzmenu': [
        ('player', '{l}-menu-player', ('Player', 'Sliders for health, stamina and more; 5 pins a value so the game can\'t change it.'),
         ('Spieler', 'Regler für Gesundheit, Ausdauer und mehr; 5 heftet einen Wert an, das Spiel ändert ihn dann nicht.')),
        ('hud', '{l}-drive-hud', ('HUD', 'Six displays beside the road, each switched on by itself.'),
         ('HUD', 'Sechs Anzeigen am Straßenrand, jede einzeln einschaltbar.')),
        ('settings', '{l}-menu-hud-tab', ('HUD settings', 'Dial or digits, km/h or mph, where and how big.'),
         ('HUD-Einstellungen', 'Rundtacho oder Ziffern, km/h oder mph, Position und Größe.')),
        ('wanted', '{l}-drive-wanted', ('Wanted level', 'Set it, cap it, and choose how fast the police notice you.'),
         ('Fahndung', 'Setzen, begrenzen und wählen, wie schnell die Polizei dich bemerkt.')),
    ],
    'luzhook': [
        ('history', '{l}-luz-history', ('One history', 'LuzHook, Luz and LuzMenu share their notifications: the last 32 in F3.'),
         ('Ein Verlauf', 'LuzHook, Luz und LuzMenu teilen ihre Meldungen: die letzten 32 unter F3.')),
        ('keys', '{l}-luz-conflict', ('Manifests', 'A .luz.json beside a plugin tells Luz its keys and settings.'),
         ('Manifeste', 'Eine .luz.json neben einem Plugin nennt Luz seine Tasten und Einstellungen.')),
        ('profiles', '{l}-luz-profiles', ('Profiles and reload', 'Insert reloads every plugin without restarting the game.'),
         ('Profile und Neuladen', 'Einfg lädt alle Plugins neu, ohne das Spiel neu zu starten.')),
    ],
}


def images():
    out = repo / 'docs/brand'
    out.mkdir(parents=True, exist_ok=True)
    if not (proof / 'hero-luz.png').exists():
        # Keep existing graded docs/brand assets when proof/ was not regenerated in this run.
        shutil.copy(repo / 'brand/luz-wordmark-clear.svg', out / 'luz-wordmark.svg')
        shutil.copy(repo / 'brand/luz-wordmark-flat.svg', out / 'luz-wordmark-flat.svg')
        return
    for old in out.iterdir():  # everything here is made below
        if old.suffix in ('.png', '.jpg', '.svg') and not old.name.startswith('installer-'): old.unlink()
    for r in names:
        shutil.copy(proof / f'hero-{r}.png', out / f'hero-{r}.png')
        for lang in ('en', 'de'):
            for key, src, *_ in gallery[r]:
                card(src.format(l=lang), out / f'{lang}-{key}.jpg')
    shutil.copy(proof / 'social-luz.png', out / 'social.png')
    shutil.copy(repo / 'brand/luz-wordmark-clear.svg', out / 'luz-wordmark.svg')
    shutil.copy(repo / 'brand/luz-wordmark-flat.svg', out / 'luz-wordmark-flat.svg')
    scene(shots / 'ingame-4-live-hud.jpg', out / 'live-hud.jpg')


# ---- Words ----------------------------------------------------------------------------------------------------------

DOWNLOADS = {
    'en': [(f'LuzInstaller-v{VERSION}-win64.exe', '**Recommended:** Native Luz Installer & Updater for VODKA. Auto-detects paths, resolves dependencies, updates LuzHook, Luz, LuzMenu & [LuzLink](https://github.com/acuteflower/luzlink), with live in-game hot-reload.'),
           (f'Luz-v{VERSION}-windows-x64.zip', 'Manual all-in-one ZIP: LuzHook, Luz, LuzMenu, their manifests, SDK and `install.ps1`.'),
           (f'LuzHook-v{VERSION}-sdk.zip', 'For writing plugins: LuzHook.dll, the SDK headers and import library, an example manifest.')],
    'de': [(f'LuzInstaller-v{VERSION}-win64.exe', '**Empfohlen:** Nativer Luz Installer & Updater für VODKA. Erkennt Pfade automatisch, löst Abhängigkeiten auf, hält LuzHook, Luz, LuzMenu & [LuzLink](https://github.com/acuteflower/luzlink) aktuell — inkl. Live-Hot-Reload im Spiel.'),
           (f'Luz-v{VERSION}-windows-x64.zip', 'Manuelles Komplett-ZIP: LuzHook, Luz, LuzMenu, Manifeste, SDK und `install.ps1`.'),
           (f'LuzHook-v{VERSION}-sdk.zip', 'Zum Plugin-Schreiben: LuzHook.dll, SDK-Header und Importbibliothek, ein Beispiel-Manifest.')],
}

DOCS = [('docs/plugins.md', 'Plugins and SDK', 'Plugins und SDK'), ('docs/dev-mode.md', 'Dev mode', 'Dev-Modus'),
        ('docs/safety.md', 'Crash reports, save backups', 'Absturzberichte, Sicherungen'), ('docs/layers.md', 'Layers', 'Layer'),
        ('luz/README.md', 'Inside Luz and LuzMenu', 'Luz und LuzMenu von innen'), ('examples/README.md', 'Examples', 'Beispiele'),
        ('CHANGELOG.md', 'Changelog', 'Änderungen')]

T = {  # shared words, (en, de)
    'download': ('Download', 'Herunterladen'), 'install': ('Install', 'Installieren'), 'source': ('Source', 'Quellcode'),
    'gallery': ('Look inside', 'Ein Blick hinein'), 'keys': ('Keys', 'Tasten'), 'faq': ('Questions', 'Fragen'),
    'contribute': ('Contribute', 'Mitmachen'), 'issue': ('Report a problem', 'Fehler melden'),
    'status': (f'{VERSION} · in testing', f'{VERSION} · im Test'),
    'pending': ('The first release is being tested in game. Feedback is welcome.',
                'Der erste Release wird gerade im Spiel getestet. Rückmeldungen sind willkommen.'),
    'offline': ('Offline story mode only. Nothing here touches online play.',
                'Nur für den Offline-Storymodus. Nichts davon berührt das Online-Spiel.'),
    'render': ('Previews: the real menus, drawn by their own renderer over in-game screenshots.',
               'Vorschauen: die echten Menüs, mit ihrem eigenen Renderer über Screenshots aus dem Spiel gezeichnet.'),
    'live': ('Real in-game screenshot: the HUD\'s speedometer and frame rate while driving.',
             'Echter Screenshot aus dem Spiel: Tacho und Bildrate des HUD während der Fahrt.'),
    'legal': ('Independent fan project for offline story mode. Not affiliated with Rockstar Games or Take-Two '
              'Interactive. Screenshots show the game; the menus, logo and code are the project\'s own.',
              'Unabhängiges Fanprojekt für den Offline-Storymodus. Keine Verbindung zu Rockstar Games oder Take-Two '
              'Interactive. Die Screenshots zeigen das Spiel; Menüs, Logo und Code gehören zum Projekt.'),
    'family': ('The Luz family', 'Die Luz-Familie'),
    'part': ('{name} is part of Luz and comes in the same download as LuzHook, Luz and LuzMenu: [download and install](index.html#install).',
             '{name} ist Teil von Luz und kommt im selben Download wie LuzHook, Luz und LuzMenu: [herunterladen und installieren](de.html#installieren).'),
}

FAMILY = [  # (repo, key, en (role, line, points), de (...))
    ('luz', 'F3', ('Mod manager', 'Your mods, one key away.',
                   ['Every LuzHook plugin and layer mod on and off', 'Favourites, profiles (F7 switches), key conflicts',
                    'Each mod\'s settings from its manifest', 'Safe start after a crash, with undo']),
     ('Mod-Manager', 'Deine Mods auf einen Tastendruck.',
      ['Jedes LuzHook-Plugin und jeden Layer-Mod ein- und ausschalten', 'Favoriten, Profile (F7 wechselt), Tastenkonflikte',
       'Die Einstellungen jedes Mods aus seinem Manifest', 'Sicherer Start nach einem Absturz, mit Rückgängig'])),
    ('luzmenu', 'F2', ('Trainer and HUD', 'Set up your character and your drive.',
                       ['Health, stamina, regeneration, invincibility', 'Running speed, jump height, gliding, swimming',
                        'Wanted level, cash, who ignores you', 'A HUD: speedometer, coordinates, FPS, chase timer, pins']),
     ('Trainer und HUD', 'Stell deine Figur und deine Fahrt ein.',
      ['Gesundheit, Ausdauer, Heilung, Unverwundbarkeit', 'Laufgeschwindigkeit, Sprunghöhe, Gleiten, Schwimmen',
       'Fahndung, Geld, wer dich ignoriert', 'Ein HUD: Tacho, Koordinaten, FPS, Fahndungs-Timer, Angeheftetes'])),
    ('luzhook', 'Insert', ('Runtime and SDK', 'The hook that runs them.',
                           ['Finds the game under any layer and binds its 6,829 named natives', 'Loads and hot-reloads plugins (Insert & Installer IPC)',
                            'Crash reports and save-game backups', 'A C++ SDK, mouse native console and in-game tests']),
     ('Laufzeit und SDK', 'Der Hook, der alles ausführt.',
      ['Findet das Spiel unter jedem Layer und bindet alle 6.829 benannten Natives', 'Lädt Plugins und lädt sie live neu (Einfg & Installer-IPC)',
       'Absturzberichte und Spielstand-Sicherungen', 'Ein C++-SDK, Maus-Native-Konsole und Spieltests'])),
    ('luzlink', 'F4', ('Two-player co-op', 'Jason and Lucia, together.',
                       ['Peer-to-peer story co-op over an encrypted UDP channel (Protocol 5)', 'Roles, character swap, shared vehicles/entities, vitals & outfits',
                        'Built-in F4 Luz card, diagnostics & offline ghost mode', 'Install & update directly via Luz Installer']),
     ('Koop zu zweit', 'Jason und Lucia, gemeinsam.',
      ['Peer-to-Peer-Koop über verschlüsselten UDP-Kanal (Protokoll 5)', 'Rollen, Figurentausch, geteilte Fahrzeuge/Entities, Vitalwerte & Outfits',
       'Eigene F4-Luz-Karte, Diagnose & lokaler Geist-Modus', 'Direkt über den Luz Installer installier- und aktualisierbar'])),
]

KEYS = {
    'en': [('F3', 'Luz: open and close the mod manager & Updates tab'), ('F2', 'LuzMenu: open and close the trainer'),
           ('F4', 'LuzLink: open and close the co-op card (optional)'),
           ('F7', 'Luz: the next profile, from anywhere'), ('Insert', 'LuzHook: reload every plugin'),
           ('7 / 9', 'In a menu: the tab before / after (number pad)'), ('8 / 2', 'In a menu: up / down'),
           ('4 / 6', 'Change the selected value (held: faster)'), ('5', 'Switch, or pin a live value'),
           ('Del', 'Back to the game\'s value'), ('`', 'LuzHook\'s native console (dev mode only)')],
    'de': [('F3', 'Luz: Mod-Manager & Updates-Reiter öffnen/schließen'), ('F2', 'LuzMenu: Trainer öffnen und schließen'),
           ('F4', 'LuzLink: Koop-Karte öffnen und schließen (optional)'),
           ('F7', 'Luz: nächstes Profil, von überall'), ('Einfg', 'LuzHook: alle Plugins neu laden'),
           ('7 / 9', 'Im Menü: Reiter davor / danach (Nummernblock)'), ('8 / 2', 'Im Menü: hoch / runter'),
           ('4 / 6', 'Markierten Wert ändern (gehalten: schneller)'), ('5', 'Umschalten oder Livewert anheften'),
           ('Entf', 'Zurück zum Wert des Spiels'), ('`', 'Native-Konsole von LuzHook (nur im Dev-Modus)')],
}

LAYERS = [('VIctory and forks (foxhound …)', r'%LOCALAPPDATA%\victory\mods'),
          ('darner', r'%DARNER_HOME%\mods  or  %LOCALAPPDATA%\darner\mods'),
          ('larp', r'<larp.exe folder>\mods  or  %LOCALAPPDATA%\larp\mods'),
          ('VODKA', r'<vodka.exe folder>\mods  (or LARP_MODS_DIR)')]

INSTALL = {
    'en': [('Run Luz Installer (VODKA)', f'Download **`LuzInstaller-v{VERSION}-win64.exe`** from [Releases]({releases}) and launch it. It installs itself to `%LOCALAPPDATA%\\Luz\\`, automatically detects your VODKA runner & GTA VI game folder, creates `mods\\` if needed, and moves conflicting ViceHook files aside safely.'),
           ('Pick components', 'LuzHook is installed automatically as the required base; Luz and LuzMenu are pre-selected, and **[LuzLink](https://github.com/acuteflower/luzlink)** co-op can be enabled with one click. Click **Install** — every archive is SHA-256 verified.'),
           ('Play & stay updated', 'Start story mode: **F3** for Luz, **F2** for LuzMenu, **F4** for LuzLink. When a newer version ships, Luz notifies you in game; clicking **Update now** opens Luz Installer, updates plugins live via **hot-reload**, and returns focus straight to the game (or cleanly restarts VODKA on LuzHook updates).'),
           ('Manual ZIP (other layers)', f'For VIctory, darner or larp, unpack `Luz-v{VERSION}-windows-x64.zip` and run `powershell -ExecutionPolicy Bypass -File install.ps1 -Mods "<layer>\\mods"`.')],
    'de': [('Luz Installer starten (VODKA)', f'Lade **`LuzInstaller-v{VERSION}-win64.exe`** unter [Releases]({releases}) herunter und starte ihn. Er richtet sich unter `%LOCALAPPDATA%\\Luz\\` ein, erkennt VODKA-Runner & GTA-VI-Ordner automatisch, erstellt fehlende `mods\\`-Ordner und schiebt alte ViceHook-Dateien sicher beiseite.'),
           ('Komponenten wählen', 'LuzHook wird als Pflicht-Basis automatisch mitinstalliert; Luz und LuzMenu sind vorgewählt, **[LuzLink](https://github.com/acuteflower/luzlink)** (Koop) lässt sich per Klick zuschalten. Jedes Paket wird vor dem Entpacken per SHA-256 geprüft.'),
           ('Spielen & aktuell bleiben', 'Im Storymodus: **F3** für Luz, **F2** für LuzMenu, **F4** für LuzLink. Bei neuen Versionen meldet sich Luz im Spiel; **Jetzt aktualisieren** öffnet den Installer, lädt Plugin-Updates live per **Hot-Reload** nach und springt direkt zurück ins Spiel (bei LuzHook-Updates mit sauberem VODKA-Neustart).'),
           ('Manuelles ZIP (andere Layer)', f'Für VIctory, darner oder larp einfach `Luz-v{VERSION}-windows-x64.zip` entpacken und `powershell -ExecutionPolicy Bypass -File install.ps1 -Mods "<Layer>\\mods"` ausführen.')],
}

SAFETY = {
    'en': [('Safe start', 'If the game ended in a crash, Luz opens on its own and lists the changes made just before. One key '
                          'undoes them.'),
           ('Crash reports', 'A crash leaves `mods\\Luz\\crash\\<time>\\report.txt`: where it crashed, which plugin ran, the last '
                             'natives it called, and a minidump. Luz shows it at the next start.'),
           ('Save backups', 'Your saves (about 1 MB) are copied to `mods\\Luz\\saves` when the game starts and before story '
                            'jumps; the last 20 are kept. One goes back at the next start, and the replaced saves are kept too.'),
           ('Transparent update check', 'On start, Luz reads `catalog.json` once (read-only HTTPS, zero telemetry, no account) to notify you about updates. You can turn it off anytime in `Luz → Settings → Updates`.')],
    'de': [('Sicherer Start', 'Endete das Spiel mit einem Absturz, öffnet sich Luz von selbst und zeigt die Änderungen kurz davor. '
                              'Eine Taste macht sie rückgängig.'),
           ('Absturzberichte', 'Ein Absturz hinterlässt `mods\\Luz\\crash\\<Zeit>\\report.txt`: wo es abstürzte, welches Plugin lief, '
                               'seine letzten Natives, dazu ein Minidump. Luz zeigt ihn beim nächsten Start.'),
           ('Spielstand-Sicherung', 'Deine Spielstände (rund 1 MB) werden beim Start und vor Story-Sprüngen nach `mods\\Luz\\saves` '
                                    'kopiert, die letzten 20 bleiben. Einer kommt beim nächsten Start zurück, die ersetzten bleiben erhalten.'),
           ('Transparenter Update-Check', 'Beim Start liest Luz einmalig `catalog.json` (nur lesend, keine Telemetrie, kein Konto), um auf Updates hinzuweisen. In `Luz → Einstellungen → Updates` jederzeit abschaltbar.')],
}

MODDERS = {
    'en': [('Show up in Luz', 'Put a `<Plugin>.luz.json` beside your plugin: name, author, version, keys and settings. Luz lists '
                              'it, marks key clashes and edits its settings. [Example](https://github.com/acuteflower/luz/blob/main/examples/NightCruise.luz.json) · '
                              f'[schema]({code}/blob/main/luz/manifests/luz.schema.json)'),
           ('Write a plugin', f'An `.asi` in `mods\\Luz` with the C++ SDK: Script Hook V\'s shape, GTA VI\'s natives. '
                              f'[Plugin guide]({code}/blob/main/docs/plugins.md) · [SDK headers]({code}/tree/main/sdk/inc)'),
           ('Find what natives do', f'Dev mode adds a console (call any native), a call tracer, before/after snapshots and '
                                    f'scripted in-game tests. [Dev mode]({code}/blob/main/docs/dev-mode.md)')],
    'de': [('In Luz auftauchen', 'Leg eine `<Plugin>.luz.json` neben dein Plugin: Name, Autor, Version, Tasten und Einstellungen. '
                                 'Luz listet es, markiert Tastenkonflikte und bearbeitet seine Einstellungen. '
                                 f'[Beispiel](https://github.com/acuteflower/luz/blob/main/examples/NightCruise.luz.json) · [Schema]({code}/blob/main/luz/manifests/luz.schema.json)'),
           ('Ein Plugin schreiben', 'Eine `.asi` in `mods\\Luz` mit dem C++-SDK: aufgebaut wie Script Hook V, mit den Natives von '
                                    f'GTA VI. [Plugin-Anleitung]({code}/blob/main/docs/plugins.md) · [SDK-Header]({code}/tree/main/sdk/inc)'),
           ('Natives erforschen', 'Der Dev-Modus bringt eine Konsole (jedes Native aufrufen), einen Aufruf-Tracer, '
                                  f'Vorher-nachher-Vergleiche und Spieltests per Skript. [Dev-Modus]({code}/blob/main/docs/dev-mode.md)')],
}

FAQ = {
    'en': [('Does it work online?', 'No, and it never will. LuzHook stays in offline story mode.'),
           ('Do I need ViceHook or Script Hook?', 'No. LuzHook replaces ViceHook (it started as a fork of it). The two '
                                                  'can\'t run together; the installer moves ViceHook aside.'),
           ('Which game build?', 'Xbox Series 1.0.2.1 (build 1794606036) under a PC layer. Other builds: LuzHook binds natives '
                                 'by id and says in its log what it found.'),
           ('Where are my settings?', '`mods\\Luz\\settings`: LuzHook.ini, Luz.ini, LuzMenu.ini, profiles. Copy the folder to keep them.'),
           ('How do I remove it?', 'Delete `mods\\LuzHook.dll` and the folder `mods\\Luz`. The game itself is never changed.'),
           ('Controller?', 'Yes: Xbox pads, and PlayStation pads where the layer reads them through SDL (VODKA, larp).'),
           ('Something broke. What do I send?', f'[Open an issue]({home}/issues/new/choose) with the steps and `report.txt` from '
                                                '`mods\\Luz\\crash` if there is one. No saves, no game files.')],
    'de': [('Geht das online?', 'Nein, und das wird es nie. LuzHook bleibt im Offline-Storymodus.'),
           ('Brauche ich ViceHook oder Script Hook?', 'Nein. LuzHook ersetzt ViceHook (es begann als dessen Fork). Beide laufen '
                                                      'nicht zusammen; das Installationsskript schiebt ViceHook beiseite.'),
           ('Welche Spielversion?', 'Xbox Series 1.0.2.1 (Build 1794606036) unter einem PC-Layer. Andere Builds: LuzHook bindet '
                                    'Natives über ihre ID und schreibt ins Log, was es gefunden hat.'),
           ('Wo sind meine Einstellungen?', '`mods\\Luz\\settings`: LuzHook.ini, Luz.ini, LuzMenu.ini, Profile. Ordner kopieren, um sie zu behalten.'),
           ('Wie entferne ich es?', '`mods\\LuzHook.dll` und den Ordner `mods\\Luz` löschen. Das Spiel selbst wird nie verändert.'),
           ('Controller?', 'Ja: Xbox-Controller, und PlayStation-Controller, wo der Layer sie über SDL liest (VODKA, larp).'),
           ('Etwas ist kaputt. Was schicke ich?', f'[Issue eröffnen]({home}/issues/new/choose) mit den Schritten und `report.txt` aus '
                                                  '`mods\\Luz\\crash`, falls vorhanden. Keine Spielstände, keine Spieldateien.')],
}

LEAD = {
    'luz': {'en': ('The Luz family for GTA VI story mode', 'Light for your story mode.',
                   'Luz is a mod manager, a trainer with a driving HUD, and the hook that runs them, in one download. '
                   'Everything opens inside the game, in one look: F3 for your mods, F2 for your character and your drive. '
                   '*Luz* is Spanish for light.'),
            'de': ('Die Luz-Familie für den GTA-VI-Storymodus', 'Licht für deinen Storymodus.',
                   'Luz ist ein Mod-Manager, ein Trainer mit Fahr-HUD und der Hook, der beides ausführt, in einem Download. '
                   'Alles öffnet sich im Spiel, in einem Look: F3 für deine Mods, F2 für deine Figur und deine Fahrt. '
                   '*Luz* ist Spanisch für Licht.')},
    'luzmenu': {'en': ('LuzMenu · trainer and HUD', 'Set up your character and your drive.',
                       'Press F2 for sliders that show the game\'s value next to yours: health, stamina, running, jumping, '
                       'wanted level. Close it and the HUD stays: speedometer, coordinates, frame rate, chase timer, pinned values.'),
                'de': ('LuzMenu · Trainer und HUD', 'Stell deine Figur und deine Fahrt ein.',
                       'F2 öffnet Regler, die den Wert des Spiels neben deinem zeigen: Gesundheit, Ausdauer, Laufen, Springen, '
                       'Fahndung. Schließt du es, bleibt das HUD: Tacho, Koordinaten, Bildrate, Fahndungs-Timer, angeheftete Werte.')},
    'luzhook': {'en': ('LuzHook · runtime, SDK and source', 'The hook under the Luz family.',
                       'LuzHook finds GTA VI under any PC layer, binds its natives and runs plugins on the game\'s script thread. '
                       'All three parts are built from this one repository, with the SDK, tests and tools.'),
                'de': ('LuzHook · Laufzeit, SDK und Quellcode', 'Der Hook unter der Luz-Familie.',
                       'LuzHook findet GTA VI unter jedem PC-Layer, bindet seine Natives und führt Plugins im Script-Thread des '
                       'Spiels aus. Alle drei Teile entstehen in diesem einen Repository, mit SDK, Tests und Werkzeugen.')},
}

MENU_FEATURES = {
    'en': [('Condition', 'Health and its maximum (50 to 500 %), healing by itself (x0 to x20), stamina and how fast it '
                         'drains, fill up, clean up (blood, dirt, wetness).'),
           ('Protection', 'Invincible, falling over or not.'),
           ('Movement', 'Running speed x0.5 to x5, jump height x1 to x10, gliding when falling, swimming speed x1 to x5.'),
           ('Wanted', 'Wanted level, the highest it can go, how fast you are wanted, who ignores you, how visible you are.'),
           ('Money', 'Your cash, +$250,000.'),
           ('HUD', 'Speedometer (dial or digits, km/h or mph, trip), health and stamina, coordinates and heading, frame rate '
                   'with history, chase timer, pinned values. All six start off; position and size are yours.')],
    'de': [('Zustand', 'Gesundheit und ihr Maximum (50 bis 500 %), Selbstheilung (x0 bis x20), Ausdauer und wie schnell sie '
                       'sinkt, alles auffüllen, sauber machen (Blut, Schmutz, Nässe).'),
           ('Schutz', 'Unverwundbar, Hinfallen an oder aus.'),
           ('Bewegung', 'Laufgeschwindigkeit x0,5 bis x5, Sprunghöhe x1 bis x10, Gleiten im Fall, Schwimmen x1 bis x5.'),
           ('Fahndung', 'Fahndungsstufe, die höchste mögliche, wie schnell du gesucht wirst, wer dich ignoriert, wie sichtbar du bist.'),
           ('Geld', 'Dein Bargeld, +250.000 $.'),
           ('HUD', 'Tacho (rund oder Ziffern, km/h oder mph, Strecke), Gesundheit und Ausdauer, Koordinaten und Richtung, Bildrate '
                   'mit Verlauf, Fahndungs-Timer, angeheftete Werte. Alle sechs sind anfangs aus; Position und Größe bestimmst du.')],
}

HOOK_PARTS = {
    'en': [('For players', 'Nothing to do: LuzHook comes with [Luz](index.html#install), installs with it and runs the plugins. Insert '
                           'reloads them, `mods\\Luz\\LuzHook.log` says what it found.'),
           ('Under the hood', 'Finds the game by its debug record under VIctory, darner, larp or VODKA; binds 6,829 natives by id '
                              '(names from a NativeDB, 207 more since 1.0); runs plugin scripts as fibers on the game\'s script '
                              'thread; keyboard and pads; an overlay the plugins draw on.'),
           ('Safety', 'Crash reports with the running plugin and its last natives; save-game backups with undo; a native that '
                      'faults three times in a row is not called again.'),
           ('Dev mode', '`dev=1` in `settings\\LuzHook.ini`: a console (the key left of 1) that calls any native, a call tracer, `snap` / `diff` '
                        'before and after, and in-game tests (`test`, `expect`, `press`) run from a file.')],
    'de': [('Für Spieler', 'Nichts zu tun: LuzHook kommt mit [Luz](de.html#installieren), wird mit installiert und führt die Plugins aus. Einfg '
                           'lädt sie neu, `mods\\Luz\\LuzHook.log` sagt, was es gefunden hat.'),
           ('Unter der Haube', 'Findet das Spiel über seinen Debug-Eintrag unter VIctory, darner, larp oder VODKA; bindet 6.829 Natives '
                               'über ihre ID (Namen aus einer NativeDB, seit 1.0 207 mehr); führt Plugin-Skripte als Fibers im '
                               'Script-Thread des Spiels aus; Tastatur und Controller; ein Overlay zum Zeichnen.'),
           ('Sicherheit', 'Absturzberichte mit dem laufenden Plugin und seinen letzten Natives; Spielstand-Sicherungen mit '
                          'Rückgängig; ein Native, das dreimal hintereinander abstürzt, wird nicht mehr aufgerufen.'),
           ('Dev-Modus', '`dev=1` in `settings\\LuzHook.ini`: eine Konsole (Taste links neben der 1), die jedes Native aufruft, ein Aufruf-Tracer, '
                         '`snap` / `diff` vorher und nachher, und Spieltests (`test`, `expect`, `press`) aus einer Datei.')],
}

BUILD = '''cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
powershell -ExecutionPolicy Bypass -File tools\\test.ps1
cmake --install build --prefix stage --config Release'''


# ---- Markdown -------------------------------------------------------------------------------------------------------

# ---- README ---------------------------------------------------------------------------------------------------------

def readme(lang):
    de = lang == 'de'
    t = lambda k: T[k][de]
    pick = lambda en, dd: dd if de else en
    eyebrow, title, about = LEAD['luz'][lang]
    web = lambda r: luzlink_repo if r == 'luzlink' else (site + files[r][de])
    disp = lambda r: 'LuzLink' if r == 'luzlink' else names[r]
    anchor = 'installieren' if de else 'install'
    o = ['<p align="center"><img src="docs/brand/hero-luz.png" alt="Luz" width="100%"></p>', '',
         f'<p align="center"><a href="{web("luz")}">{pick("Website", "Webseite")}</a> &nbsp;·&nbsp; '
         f'<a href="{web("luzmenu")}">LuzMenu</a> &nbsp;·&nbsp; <a href="{web("luzhook")}">LuzHook</a> &nbsp;·&nbsp; '
         f'<a href="{luzlink_repo}">LuzLink</a> &nbsp;·&nbsp; '
         f'<a href="{releases}">{t("download")}</a> &nbsp;·&nbsp; '
         f'<a href="{"README.md" if de else "README.de.md"}">{pick("Deutsch", "English")}</a></p>', '',
         f'# {title}', '', about, '', f'> **{t("status")}** &nbsp; {t("pending")} {t("offline")}', '']
    g = gallery['luz']
    o += [f'## {t("gallery")}', '', '<table><tr>' + ''.join(
        f'<td width="20%" valign="top"><a href="docs/brand/{lang}-{k}.jpg"><img src="docs/brand/{lang}-{k}.jpg" '
        f'alt="{escape(pick(en, dd)[0])}"></a><br><sub><b>{escape(pick(en, dd)[0])}</b><br>{escape(pick(en, dd)[1])}</sub></td>'
        for k, _, en, dd in g) + '</tr></table>', '', f'<sub>{t("render")}</sub>', '',
          f'<p align="center"><img src="docs/brand/installer-{lang}.png" alt="Luz Installer" width="88%"><br><sub>'
          f'{pick("Luz Installer & Updater: automatic VODKA detection, dependency graph, SHA-256 verification and live hot-reload.", "Luz Installer & Updater: automatische VODKA-Erkennung, Abhängigkeitsgraph, SHA-256-Prüfung und Live-Hot-Reload.")}</sub></p>', '',
          f'<p align="center"><img src="docs/brand/live-hud.jpg" alt="HUD" width="100%"><br><sub>{t("live")}</sub></p>', '']
    o += [f'## {t("family")}', '', '| | | | |', '|---|---|---|---|',
          '| ' + ' | '.join(f'**[{disp(s)}]({web(s)})** · <kbd>{k}</kbd><br>{pick(en, dd)[0]}' for s, k, en, dd in FAMILY) + ' |',
          '| ' + ' | '.join(f'*{pick(en, dd)[1]}*<br>' + '<br>'.join('• ' + p for p in pick(en, dd)[2]) for s, k, en, dd in FAMILY) + ' |', '']
    o += [f'## {t("download")}', '', pick(f'Every [release]({releases}) has:', f'Jeder [Release]({releases}) enthält:'), '',
          '| | |', '|---|---|'] + [f'| `{a}` | {b} |' for a, b in DOWNLOADS[lang]] + ['']
    o += [f'## {t("install")}', ''] + [f'{i}. **{h}** · {b}' for i, (h, b) in enumerate(INSTALL[lang], 1)]
    o += ['', '| Layer | ' + pick('Mods folder', 'Mods-Ordner') + ' |', '|---|---|'] + [f'| {a} | `{b}` |' for a, b in LAYERS]
    o += ['', '```', 'mods\\', '  LuzHook.dll', '  Luz\\', '    Luz.asi  LuzMenu.asi  *.luz.json  LuzHook.log',
          '    settings\\  crash\\  saves\\', '```', '']
    o += [f'## {t("keys")}', '', '| | |', '|---|---|'] + [f'| <kbd>{k}</kbd> | {d} |' for k, d in KEYS[lang]] + ['']
    o += [f'## LuzMenu', '', pick(f'The trainer and HUD, F2. [More on its page]({web("luzmenu")}).',
                                  f'Trainer und HUD, F2. [Mehr auf seiner Seite]({web("luzmenu")}).'), '']
    o += [f'- **{h}** · {b}' for h, b in MENU_FEATURES[lang]] + ['']
    o += [f'## {pick("Play safe", "Sicher spielen")}', ''] + [f'- **{h}** · {b}' for h, b in SAFETY[lang]] + ['']
    o += [f'## {pick("For modders", "Für Modder")}', ''] + [f'- **{h}** · {b}' for h, b in MODDERS[lang]] + ['']
    o += [f'## {pick("Building", "Bauen")}', '', pick('Windows x64, Visual Studio 2022 (Desktop C++), CMake 3.21+, Python 3:',
                                                      'Windows x64, Visual Studio 2022 (Desktop C++), CMake 3.21+, Python 3:'),
          '', '```powershell', BUILD, '```', '',
          pick('`tools\\test.ps1` runs every check that needs no game. `tools\\package.ps1` makes the release downloads in `dist\\`.',
               '`tools\\test.ps1` führt alle Prüfungen aus, die kein Spiel brauchen. `tools\\package.ps1` baut die Release-Downloads in `dist\\`.'),
          '', f'**{pick("Documentation", "Dokumentation")}:** ' + ' · '.join(f'[{pick(e, d)}]({p})' for p, e, d in DOCS), '']
    o += [f'## {t("faq")}', ''] + [f'<details><summary><b>{escape(q)}</b></summary>\n\n{a}\n\n</details>' for q, a in FAQ[lang]] + ['']
    o += [f'## {t("contribute")}', '', pick(f'Pull requests welcome: [guide](CONTRIBUTING.md) · [{t("issue")}]({home}/issues/new/choose).',
                                            f'Beiträge sind willkommen: [Leitfaden](CONTRIBUTING.md) · [{t("issue")}]({home}/issues/new/choose).'), '']
    o += ['## Credits', '', pick('LuzHook started as a fork of [ViceHook](https://github.com/0x000NULL/vicehook) by Ethan Aldrich (MIT). '
                                 'Native names and types from ScriptHook VI\'s / modpapi\'s NativeDB (CC BY 4.0). MinHook by Tsuda '
                                 'Kageyu (BSD 2-Clause). Details: [NOTICE.md](NOTICE.md).',
                                 'LuzHook begann als Fork von [ViceHook](https://github.com/0x000NULL/vicehook) von Ethan Aldrich (MIT). '
                                 'Native-Namen und -Typen aus der NativeDB von ScriptHook VI / modpapi (CC BY 4.0). MinHook von '
                                 'Tsuda Kageyu (BSD 2-Clause). Details: [NOTICE.md](NOTICE.md).'), '',
          '---', '', f'<sub>[MIT](LICENSE) · {t("legal")}</sub>']
    return '\n'.join(o)


# ---- HTML -----------------------------------------------------------------------------------------------------------

EXTRA_CSS = '''
.brandmark{height:34px;vertical-align:middle;margin:-6px -4px -8px -10px}
.family{display:grid;grid-template-columns:repeat(2,1fr);gap:22px}
.family article{background:linear-gradient(160deg,#ffffff10,#ffffff04);border:1px solid var(--line);border-radius:20px;padding:26px}
.family h3{font-size:25px;letter-spacing:-.02em;display:flex;justify-content:space-between;align-items:center}
.family em{display:block;color:#fff;font-style:normal;font-weight:650;margin:6px 0 12px}
.family ul{margin:0;padding-left:18px;color:var(--muted)}
.family a{display:inline-block;margin-top:16px;font-weight:700;text-decoration:none;color:var(--c)}
.cols{display:grid;grid-template-columns:repeat(2,1fr);gap:18px 46px}
.cols div{padding:18px 0;border-bottom:1px solid var(--line)}
.cols b{display:block;font-size:19px;margin-bottom:6px}
.downloads{display:grid;grid-template-columns:repeat(3,1fr);gap:16px;margin:0 0 36px}
.downloads div{border:1px solid var(--line);border-radius:16px;padding:18px 20px;background:#ffffff08}
.downloads div:first-child{border-color:var(--accent);background:linear-gradient(160deg,#ff8fbd22,#ffffff06)}
.downloads code{display:inline-block;margin-bottom:8px;font-size:13.5px}
.downloads p{margin:0;font-size:15px}
ol.install{counter-reset:s;list-style:none;padding:0;margin:0;display:grid;gap:16px}
ol.install li{counter-increment:s;display:grid;grid-template-columns:56px 1fr;gap:16px;align-items:start}
ol.install li:before{content:counter(s);width:44px;height:44px;border-radius:50%;display:grid;place-items:center;font-weight:800;
 background:var(--accent);color:#181126}
code{font:14.5px ui-monospace,Consolas,monospace;background:#ffffff12;border-radius:6px;padding:1px 6px;color:#fff}
pre{background:#0b0a19;border:1px solid var(--line);border-radius:14px;padding:18px;overflow:auto;color:#e9e4f6}
table.layers{border-collapse:collapse;width:100%;margin-top:26px;font-size:15px}
table.layers td{padding:10px 8px;border-bottom:1px solid var(--line);color:var(--muted)}
table.layers td:first-child{color:#fff;font-weight:650;width:30%}
details{border-bottom:1px solid var(--line);padding:16px 0}
summary{cursor:pointer;font-weight:700;font-size:18px}
details p{margin-top:10px}
.live{margin:0 0 14px}
.live img{border-radius:22px;border:1px solid var(--line);width:100%;height:auto;display:block}
.live figcaption{font-size:14px;color:var(--muted);margin-top:10px}
.banner{border:1px solid var(--line);border-left:3px solid var(--accent);border-radius:14px;padding:16px 20px;margin-bottom:34px;background:#ffffff08}
.doclinks{display:flex;flex-wrap:wrap;gap:10px;margin-top:22px}
.doclinks a{border:1px solid var(--line);border-radius:999px;padding:8px 14px;text-decoration:none;color:#fff;font-weight:600;font-size:15px}
@media(max-width:800px){.family,.cols,.downloads{grid-template-columns:1fr}}
'''


def page(r, lang):
    de = lang == 'de'
    t = lambda k: T[k][de]
    pick = lambda en, dd: dd if de else en
    eyebrow, title, about = LEAD[r][lang]
    anchor = 'installieren' if de else 'install'
    install_href = f'#{anchor}' if r == 'luz' else f'{href("luz", de)}#{anchor}'
    nav = ''.join(f'<a href="{href(s, de)}"' + (' aria-current="page"' if s == r else '') + f'>{names[s]}</a>' for s in names) + f'<a href="{luzlink_repo}">LuzLink ↗</a>'
    g = gallery[r]
    tabs = ''.join(f'<button type="button" aria-pressed="{str(i == 1).lower()}" data-image="brand/{lang}-{k}.jpg"><span>0{i}</span>'
                   f'<span><b>{escape(pick(en, dd)[0])}</b><small>{escape(pick(en, dd)[1])}</small></span></button>'
                   for i, (k, _, en, dd) in enumerate(g, 1))
    first = f'brand/{lang}-{g[0][0]}.jpg'
    s = []
    if r != 'luz':
        s.append(f'<div class="banner">{md_links(t("part").format(name=names[r]))}</div>')
    s.append(f'''<section id="preview" class="gallery"><div><div class="eyebrow">{t("gallery")}</div>
<h2>{pick("How it looks in the game", "So sieht es im Spiel aus")}</h2>{tabs}<p class="note">{t("render")}</p></div>
<figure><a href="{first}"><img width="876" height="1440" src="{first}" alt=""></a></figure></section>''')
    s.append(f'<section><figure class="live"><img src="brand/live-hud.jpg" alt="" width="1600" height="900">'
             f'<figcaption>{t("live")}</figcaption></figure></section>')
    if r == 'luz':
        s.append(f'<section><figure class="live"><img src="brand/installer-{lang}.png" alt="Luz Installer" width="940" height="690">'
                 f'<figcaption>{pick("Luz Installer & Updater: automatic VODKA detection, dependency graph, SHA-256 verification and live in-game hot-reload.", "Luz Installer & Updater: automatische VODKA-Erkennung, Abhängigkeitsgraph, SHA-256-Prüfung und Live-Hot-Reload im Spiel.")}</figcaption></figure></section>')
        disp = lambda sr: 'LuzLink' if sr == 'luzlink' else names[sr]
        link_for = lambda sr: luzlink_repo if sr == 'luzlink' else (href(sr, de) if sr != 'luz' else '#preview')
        arts = ''.join(f'''<article style="--c:{colors[sr]}"><h3>{disp(sr)} <kbd>{k}</kbd></h3><div class="eyebrow" style="color:{colors[sr]}">{pick(en, dd)[0]}</div>
<em>{pick(en, dd)[1]}</em><ul>{"".join(f"<li>{escape(p)}</li>" for p in pick(en, dd)[2])}</ul>
<a href="{link_for(sr)}">{pick("More on", "Mehr zu")} {disp(sr)} →</a></article>''' for sr, k, en, dd in FAMILY)
        s.append(f'<section id="family"><div class="eyebrow">{t("family")}</div><h2>{pick("Four parts, one installer", "Vier Teile, ein Installer")}</h2>'
                 f'<div class="family">{arts}</div></section>')
        downloads = ''.join(f'<div><code>{escape(a)}</code><p>{md_links(b)}</p></div>' for a, b in DOWNLOADS[lang])
        steps = ''.join(f'<li><div><b>{escape(h)}</b><p>{md_links(b)}</p></div></li>' for h, b in INSTALL[lang])
        layers = ''.join(f'<tr><td>{escape(a)}</td><td><code>{escape(b)}</code></td></tr>' for a, b in LAYERS)
        s.append(f'<section id="{anchor}"><div class="eyebrow">{t("download")}</div>'
                 f'<h2>{pick("Download, then four steps", "Herunterladen, dann vier Schritte")}</h2><div class="downloads">{downloads}</div>'
                 f'<ol class="install">{steps}</ol><table class="layers">{layers}</table>'
                 f'<div class="actions"><a href="{releases}">{t("download")} ↗</a></div></section>')
        keys = ''.join(f'<li><kbd>{escape(k)}</kbd><span>{escape(d)}</span></li>' for k, d in KEYS[lang])
        safety = ''.join(f'<div><b>{escape(h)}</b><p>{md_links(b)}</p></div>' for h, b in SAFETY[lang])
        s.append(f'<section class="split"><div><div class="eyebrow">{t("keys")}</div><h2>{pick("All on keys", "Alles auf Tasten")}</h2>'
                 f'<ul class="steps">{keys}</ul></div><div><div class="eyebrow">{pick("Safety", "Sicherheit")}</div>'
                 f'<h2>{pick("Play safe", "Sicher spielen")}</h2><div class="cols" style="grid-template-columns:1fr">{safety}</div></div></section>')
        mod = ''.join(f'<div><b>{escape(h)}</b><p>{md_links(b)}</p></div>' for h, b in MODDERS[lang])
        s.append(f'<section><div class="eyebrow">{pick("For modders", "Für Modder")}</div><h2>{pick("Bring your mod into Luz", "Bring deinen Mod in Luz")}</h2>'
                 f'<div class="cols">{mod}</div><div class="actions"><a href="{href("luzhook", de)}">LuzHook →</a></div></section>')
        faq = ''.join(f'<details><summary>{escape(q)}</summary><p>{md_links(a)}</p></details>' for q, a in FAQ[lang])
        s.append(f'<section><div class="eyebrow">{t("faq")}</div><h2>{pick("Common questions", "Häufige Fragen")}</h2>{faq}</section>')
    elif r == 'luzmenu':
        feats = ''.join(f'<div><b>{escape(h)}</b><p>{escape(b)}</p></div>' for h, b in MENU_FEATURES[lang])
        s.append(f'<section><div class="eyebrow">{pick("Features", "Funktionen")}</div><h2>{pick("What LuzMenu does", "Was LuzMenu kann")}</h2>'
                 f'<div class="cols">{feats}</div></section>')
        keys = ''.join(f'<li><kbd>{escape(k)}</kbd><span>{escape(d)}</span></li>' for k, d in KEYS[lang][1:2] + KEYS[lang][4:9])
        s.append(f'<section class="split"><div><div class="eyebrow">{t("keys")}</div><h2>{pick("Controls", "Steuerung")}</h2><ul class="steps">{keys}</ul></div>'
                 f'<div><div class="eyebrow">{pick("HUD presets", "HUD-Vorlagen")}</div><h2>{pick("Ready setups", "Fertige Zusammenstellungen")}</h2><p>'
                 f'{pick("Three HUD setups to copy into settings: drive, explore, minimal.", "Drei HUD-Zusammenstellungen zum Kopieren in die Einstellungen: Fahren, Erkunden, Minimal.")}</p>'
                 f'<div class="actions"><a href="{code}/tree/main/examples/hud">{pick("HUD presets", "HUD-Vorlagen")} ↗</a>'
                 f'<a href="{install_href}">{t("install")}</a></div></div></section>')
    else:
        parts = ''.join(f'<div><b>{escape(h)}</b><p>{md_links(b)}</p></div>' for h, b in HOOK_PARTS[lang])
        s.append(f'<section><div class="eyebrow">LuzHook</div><h2>{pick("What LuzHook does", "Was LuzHook macht")}</h2><div class="cols">{parts}</div></section>')
        docs = ''.join(f'<a href="{code}/blob/main/{p}">{pick(e, d)}</a>' for p, e, d in DOCS)
        s.append(f'<section><div class="eyebrow">{pick("Build", "Bauen")}</div><h2>{pick("From source", "Aus dem Quellcode")}</h2>'
                 f'<pre>{escape(BUILD)}</pre><div class="doclinks">{docs}</div><div class="actions"><a href="{code}">{t("source")} ↗</a>'
                 f'<a href="{releases}">SDK ↗</a></div></section>')
    other = files[r][not de]
    return f'''<!doctype html>
<html lang="{lang}">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>{escape(eyebrow)}</title>
<meta name="description" content="{escape(about)}">
<meta property="og:title" content="{escape(eyebrow)}"><meta property="og:description" content="{escape(about)}">
<meta property="og:image" content="{site}brand/social.png"><meta name="twitter:card" content="summary_large_image">
<meta name="theme-color" content="#100e21">
<link rel="icon" href="brand/luz-wordmark-flat.svg">
<link rel="stylesheet" href="brand/site.css">
<link rel="alternate" hreflang="{pick("de", "en")}" href="{other}">
<script defer src="brand/gallery.js"></script>
</head>
<body style="--accent:{colors[r]}">
<nav><div><a href="{href("luz", de)}"><img class="brandmark" src="brand/luz-wordmark.svg" alt="Luz"></a>{nav}</div>
<div><a href="{other}">{pick("Deutsch", "English")}</a><a href="{code}">GitHub ↗</a></div></nav>
<main>
<header><img src="brand/hero-{r}.png" width="1600" height="600" style="height:auto" alt="{escape(eyebrow)}"></header>
<div class="lead"><div><div class="eyebrow">{escape(eyebrow)}</div><h1>{escape(title)}</h1><p>{md_links(about)}</p>
<div class="actions"><a href="{releases}">{t("download")} ↗</a><a href="{install_href}">{t("install")}</a><a href="#preview">{t("gallery")} ↓</a></div></div>
<p class="status"><strong>{t("status")}</strong>{t("pending")} {t("offline")}</p></div>
{"".join(s)}
</main><footer><span>{t("legal")}</span><span><a href="{code}/blob/main/NOTICE.md">Credits</a> · MIT</span></footer>
</body></html>'''


# ---- Write ----------------------------------------------------------------------------------------------------------

if __name__ == '__main__':
    images()
    put(repo / 'docs/brand/site.css', (here / 'site.css').read_text(encoding='utf-8') + EXTRA_CSS)
    shutil.copy(here / 'gallery.js', repo / 'docs/brand/gallery.js')
    put(repo / 'docs/.nojekyll', '')
    for r in names:
        for de in (False, True):
            put(repo / 'docs' / files[r][de], page(r, 'de' if de else 'en'))
    put(repo / 'README.md', readme('en'))
    put(repo / 'README.de.md', readme('de'))
    import publish
    print('written', repo)
