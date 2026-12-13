"""Shared content for the Luz family. Only display approved captures present on disk."""
from pathlib import Path
from html import escape
import json
from PIL import Image

root = Path(__file__).resolve().parents[2]
folder = root / 'docs/brand/ingame'
host = 'https://acuteflower.github.io/luz/brand/ingame/'
slots = json.loads((folder / 'shots.json').read_text('utf8'))


def gallery(product, de, web):
    cards = []
    for key, captions in slots.items():
        if product != 'Luz' and not key.startswith(product.lower() + '-'):
            continue
        paths = [folder / (key + ext) for ext in ('.jpg', '.png', '.webp')]
        found = [p for p in paths if p.is_file()]
        if not found:
            continue
        if len(found) != 1:
            raise ValueError(f'Choose one file for {key}')
        p = found[0]
        with Image.open(p) as image:
            w, h = image.size
            image.verify()
        caption = escape(captions[int(de)])
        if web:
            src = 'brand/ingame/' + p.name
            cards.append(f'<figure><a href="{src}"><img src="{src}" loading="lazy" width="{w}" height="{h}" alt="{caption}"></a><figcaption style="padding:16px">{caption}</figcaption></figure>')
        else:
            src = host + p.name
            cards.append(f'[![{caption}]({src})]({src})\n\n_{caption}_')
    if not cards:
        return ''
    title = 'Direkt aus dem Spiel' if de else 'In-game screenshots'
    if web:
        return f'<section id="ingame"><h2>{title}</h2><div style="display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,390px),1fr));gap:22px">{"".join(cards)}</div></section>'
    return '## ' + title + '\n\n' + '\n\n'.join(cards) + '\n\n'


def invitation(product, de, web):
    def t(en, german):
        return german if de else en
    link = product == 'LuzLink'
    repo = 'https://github.com/acuteflower/' + ('luzlink' if link else 'luz')
    issue = repo + '/issues/new?template=collaboration.md'
    guide = repo + '/blob/main/CONTRIBUTING.md'
    photos = 'https://github.com/acuteflower/luz/blob/main/docs/brand/ingame/README.md'
    title = t('Collaborate with us', 'Mach mit bei ' + product)
    intro = t('We welcome collaborations, from a single evening of playtesting to a shared launcher integration. You can start with a short idea in English or German.', 'Wir freuen uns über Kooperationen. Ob ihr einen Abend mit uns testet oder LuzLink in euren Launcher integrieren möchtet, eine kurze Idee auf Deutsch oder Englisch reicht für den Anfang.') if link else t('We welcome other mod teams, launcher authors, translators and players. Tell us what you are building and where the Luz family could help.', 'Wir freuen uns auf Mod-Teams, Launcher-Entwickler, Übersetzer und Spieler. Erzählt uns, woran ihr arbeitet und wo die Luz-Familie euch helfen könnte.')
    rows = [
        (t('Play together','Gemeinsam testen'),t('Try the same trip on two PCs. If a passenger disappears, tell us where the two views first differ and whether reconnecting helps.', 'Fahrt zu zweit dieselbe Strecke. Verschwindet der Beifahrer, beschreibt die erste Abweichung zwischen euren Ansichten und ob ein erneuter Beitritt hilft.')),
        (t('Build an integration','Eine Integration entwickeln'),t('Working on a launcher or another co-op mod? Share your target build and how players install updates. We can compare dependencies and plan a small compatibility test.', 'Ihr entwickelt einen Launcher oder eine andere Koop-Mod? Nennt uns euren Ziel-Build und den Updateweg. Gemeinsam können wir Abhängigkeiten prüfen und einen ersten Kompatibilitätstest planen.')),
        (t('Show both perspectives','Beide Perspektiven zeigen'),t('We would love paired screenshots, short clips and setup guides. Tell us how to credit you. Hide invite codes, addresses and Discord names before sharing.', 'Wir freuen uns über Bildpaare, kurze Clips und Anleitungen. Sagt uns, wie wir euch nennen dürfen. Blendet vor dem Teilen Codes, Adressen und Discord-Namen aus.'))
    ] if link else [
        (t('Plugin authors','Plugin-Entwicklung'),t('Show us the smallest plugin that demonstrates the SDK feature you need. A short example helps us design an API that works for other mods too.', 'Zeigt uns an einem kleinen Plugin, welche SDK-Funktion ihr braucht. Mit einem konkreten Beispiel lässt sich eine Schnittstelle entwickeln, die auch anderen Mods hilft.')),
        (t('Launcher teams','Launcher-Teams'),t('Tell us your supported runner, folder layout and update flow. We can work through version checks, shared dependencies and clean removal together.', 'Zeigt uns euren Runner, die Ordnerstruktur und den Updateablauf. Gemeinsam können wir Versionsprüfungen, geteilte Komponenten und die Deinstallation durchgehen.')),
        (t('Players and creators','Spieler und Creator'),t('Send us a guide, a translation or an in-game screenshot with your resolution, language and preferred credit. Controller and ultrawide examples are particularly useful.', 'Schickt uns eine Anleitung, Übersetzung oder Spielaufnahme mit Auflösung, Sprache und gewünschter Namensnennung. Besonders hilfreich sind Beispiele mit Controller und Ultrawide-Monitor.'))
    ]
    links = [(t('Propose a collaboration','Kooperation vorschlagen'),issue),(t('Contributing','Mitmachen'),guide),(t('Screenshot guide','Screenshot-Leitfaden'),photos)]
    if web:
        items = ''.join(f'<p><strong style="color:var(--accent)">{a}</strong><br>{b}</p>' for a,b in rows)
        actions = ''.join(f'<a href="{url}">{label} ↗</a>' for label,url in links)
        return f'<section id="collab"><div class="eyebrow">{product} · Community</div><h2>{title}</h2><p>{intro}</p>{items}<div class="actions">{actions}</div></section>'
    return f'## {title}\n\n{intro}\n\n' + '\n'.join(f'- **{a}** — {b}' for a,b in rows) + '\n\n' + ' · '.join(f'[{a}]({b})' for a,b in links) + '\n\n'


def section(product, de):
    return '<!-- community:start -->\n' + gallery(product, de, False) + invitation(product, de, False) + '<!-- community:end -->\n\n'


if __name__ == '__main__':
    # Update only explicitly selected sibling project pages.
    import sys
    for de, filename in enumerate(('README.md', 'README.de.md')):
        p = Path(sys.argv[1]) / filename
        text = p.read_text('utf8')
        start = text.index('<!-- community:start -->')
        end = text.index('<!-- community:end -->', start) + len('<!-- community:end -->')
        p.write_text(text[:start] + section('LuzLink', de).rstrip() + text[end:], 'utf8')
