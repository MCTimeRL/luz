from community import invitation, gallery, section
from pathlib import Path
import re,json
root=Path(__file__).resolve().parents[2]
docs=root/'docs'
base='https://acuteflower.github.io/luz/'
gh='https://github.com/acuteflower/luz'
release=gh+'link/releases/tag/v0.14.0'
sdk=gh+'/releases/download/v1.0.0-rc.2/LuzHook-v1.0.0-rc.2-sdk.zip'
urls=[]
for de in (False,True):
 def t(a,b):return b if de else a
 suffix=t('.html','.de.html')
 home=t('index.html','de.html')
 link='luzlink'+suffix
 hook='luzhook'+suffix
 for name,en,ger in [('Luz','index.html','de.html'),('LuzHook','luzhook.html','luzhook.de.html'),('LuzMenu','luzmenu.html','luzmenu.de.html'),('LuzLink','luzlink.html','luzlink.de.html')]:
  path=t(en,ger)
  url=base+path
  urls.append(url)
  title,desc={
   'Luz':t(('Luz | GTA VI mod manager, installer and LuzHook','Install GTA 6 story mode mods on Windows. Manage plugins with F3, open the driving HUD with F2 or add LuzLink for two players.'),('Luz | GTA 6 Mod-Manager, Installer und LuzHook','Verwalte GTA-VI-Mods mit F3, öffne das Fahr-HUD mit F2 oder installiere LuzLink für zwei Spieler.')),
   'LuzHook':t(('LuzHook | GTA VI ASI loader and C++ SDK','Download the GTA 6 story mode runtime and C++ SDK. Build an ASI plugin, reload with Insert and inspect crash reports.'),('LuzHook | GTA 6 ASI-Loader und C++ SDK','Entwickle Plugins für den Story-Modus von GTA VI. Lade das SDK herunter, teste mit Einfg und prüfe Absturzberichte.')),
   'LuzMenu':t(('LuzMenu | GTA 6 trainer and driving HUD','Customize your GTA VI story mode HUD, speedometer and player settings with F2.'),('LuzMenu | GTA 6 Trainer und Fahr-HUD','Passe Tacho, HUD und Spielerwerte im Story-Modus von GTA VI mit F2 an.')),
   'LuzLink':t(('LuzLink | GTA 6 co-op mod for two players','Play GTA VI story mode with a friend on two Windows PCs. Install LuzLink, share an invite code and meet in free roam with LuzHook and VODKA.'),('LuzLink | GTA 6 Koop-Mod für zwei Spieler','Spielt GTA VI zu zweit an zwei Windows-PCs. Installiert LuzLink mit LuzHook für VODKA und startet im Story-Modus per Einladungscode.'))
  }[name]
  meta=f"""<title>{title}</title>
<meta name="description" content="{desc}">
<link rel="canonical" href="{url}">
<link rel="alternate" hreflang="en" href="{base+en}">
<link rel="alternate" hreflang="de" href="{base+ger}">
<link rel="alternate" hreflang="x-default" href="{base+en}">
<meta property="og:url" content="{url}"><meta property="og:type" content="website">
<meta property="og:title" content="{title}"><meta property="og:description" content="{desc}">
<meta property="og:image" content="{base}brand/social.png"><meta name="twitter:card" content="summary_large_image">
<script type="application/ld+json">{json.dumps(dict({'@context':'https://schema.org','@type':'SoftwareApplication'},name=name,url=url,description=desc,operatingSystem='Windows x64',applicationCategory='GameApplication',softwareVersion='0.14.0' if name=='LuzLink' else '1.0.0-rc.2',downloadUrl=release if name=='LuzLink' else gh+'/releases/tag/v1.0.0-rc.2'),ensure_ascii=False)}</script>"""
  if name!='LuzLink':
   from importlib.util import spec_from_file_location,module_from_spec
   if 'site' not in globals():
    spec=spec_from_file_location('luzsite',Path(__file__).with_name('site.py'))
    site=module_from_spec(spec)
    spec.loader.exec_module(site)
   s=site.page(name.lower(),t('en','de')).replace(gh+'link"',link+'"').replace('LuzLink ↗','LuzLink')
   s=re.sub('<link rel="alternate"[^>]+>','',s)
   s=re.sub('<title>.*?(?=<meta name="theme-color")',meta+'\n',s,flags=re.S)
   if name=='LuzHook':
    s=re.sub('<div class="banner">.*?</div>',f"""<div class="banner"><strong>{t('Build your first ASI','Dein erstes ASI-Plugin')}</strong> · <a href="{sdk}">C++ SDK ↓</a> · <a href="{gh}/blob/main/docs/plugins.md">{t('Plugin guide','Plugin-Anleitung')}</a> · <a href="{gh}link">LuzLink {t('source','Quellcode')}</a></div>""",s)
    s=s.replace('href="'+gh+'/releases"', 'href="'+gh+'/releases/tag/v1.0.0-rc.2"')
  else:
   nav=re.search('<nav>.*?</nav>',(docs/home).read_text('utf8'),re.S)[0].replace(' aria-current="page"','').replace('href="'+link+'"','href="'+link+'" aria-current="page"').replace('href="'+t(ger,en).replace('luzlink','')+'"','href="'+t(ger,en)+'"').replace('href="'+t('de.html','index.html')+'"','href="'+t(ger,en)+'"').replace(gh+'"',gh+'link"')
   s=f"""<!doctype html><html lang="{t('en','de')}"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
{meta}
<link rel="stylesheet" href="brand/site.css">
<style>.duo{{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,260px),1fr));gap:18px}}.duo article,details{{border:1px solid #ffffff25;border-radius:20px;padding:24px;background:#ffffff06}}summary{{cursor:pointer;font-weight:700}}details+details{{margin-top:12px}}.duo b{{color:var(--accent)}}code{{overflow-wrap:anywhere}}header img{{width:100%;margin:0;height:auto}}kbd{{background:#37274c;padding:.2em .5em;border-radius:6px}}</style></head>
<body style="--accent:#94f3e5">{nav}<main>
<header><img width="1600" height="600" src="brand/hero-luzlink.png" alt="LuzLink · Two-player story co-op"></header>
<div class="lead"><div><div class="eyebrow">GTA VI · 2 {t('players','Spieler')} · Windows x64</div>
<h1>{t('You drive. I’ll navigate.','Du fährst. Ich lotse.')}</h1><p>{desc}</p>
<div class="actions"><a href="{release}">↓ LuzLink 0.14.0</a><a href="#start">{t('First session','Erste Sitzung')} ↓</a></div></div>
<p class="status"><strong>Release Candidate · 1.0.2.1</strong>{t('Story mode only. Back up saves on both PCs. Mission sync is experimental and full campaign testing is pending.','Nur Story-Modus. Sichert beide Spielstände. Der Missionsabgleich ist experimentell, ein kompletter Kampagnentest steht aus.')}</p></div>
<section id="start"><div class="eyebrow">01 — 03 / F4</div><h2>{t('Meet at the same car','Treffpunkt am Auto')}</h2><div class="duo">
<article><b>01 / {t('Both PCs','Beide PCs')}</b><p>{t('Close the game. Extract','Spiel schließen. Entpackt')} <code>LuzLink-v0.14.0-win64.zip</code> {t('and run','und startet')} <code>Install-LuzLink.cmd</code>. {t('Includes LuzHook. Windows may ask to allow UDP on private networks.','LuzHook ist dabei. Windows kann für UDP im privaten Netz nachfragen.')}</p></article>
<article><b>02 / Host</b><p>{t('Open story mode. Host a session with F4 and send the LZ- code privately. Compare the six digits by voice once connected.','Im Story-Modus mit F4 eine Sitzung öffnen. LZ-Code privat schicken. Nach dem Verbinden die sechs Ziffern mündlich vergleichen.')}</p></article>
<article><b>03 / {t('Guest','Gast')}</b><p>{t('Join with F4 and the code. Mark a car with B, hop in and use Y to chat. Stand together and press T to request a swap.','Mit F4 und Code beitreten. Mit B ein Auto markieren, einsteigen und mit Y chatten. Für einen Rollentausch nebeneinander T drücken.')}</p></article></div></section>
<section><h2>{t('Before you play','Vor der Fahrt')}</h2>
<details><summary>{t('Can I test it alone?','Kann ich allein testen?')}</summary><p>{t('F9 mirrors your movements locally. Test the connection separately with a friend.','F9 spiegelt deine Bewegungen lokal. Die Verbindung testest du separat mit einem Freund.')}</p></details>
<details><summary>{t('What if joining fails?','Was tun, wenn der Beitritt scheitert?')}</summary><p>{t('Check both versions and F4 diagnostics. Return an LR- code privately to the host if shown. Direct connections may reveal your IP to the other player.','Beide Versionen und die F4-Diagnose prüfen. Falls angezeigt, LR-Code privat an den Host zurückgeben. Bei Direktverbindungen kann dein Gegenüber deine IP sehen.')}</p></details>
<div class="actions"><a href="{gh}link/blob/main/{t('README.md','README.de.md')}">{t('Controls','Tasten')}</a><a href="{gh}link/issues/new/choose">Support</a><a href="{hook}">LuzHook SDK</a></div></section></main>
<footer>{t('Independent fan project. No affiliation with Rockstar Games.','Unabhängiges Fanprojekt ohne Verbindung zu Rockstar Games.')} · MIT</footer></body></html>"""
  if name == 'LuzLink':
   s = s.replace('brand/social.png','brand/social-luzlink.png')
   activities = [
    (t('Take the long way home','Der lange Weg nach Hause'), t('Meet at the workshop, pick up a friend and swap seats. The driver picks the radio station. The passenger can tag a moving car with B or send directions with Y. Try a bike, a boat or a flight on the next trip.', 'Trefft euch an der Werkstatt, steigt zusammen ein und tauscht die Sitze. Der Fahrer wählt den Radiosender, der Beifahrer markiert mit B ein fahrendes Auto oder lotst euch über Y durch die Stadt. Probiert danach ein Motorrad, ein Boot oder einen Flug aus.')),
    (t('Split up and meet again','Jeder hat eigene Pläne'), t('Explore separate interiors, invite your partner to a side activity or head out on a store robbery together. The default payout is split evenly. Save a favourite ride in the four-slot garage, share supplies and invite a friend home.', 'Erkundet getrennt verschiedene Gebäude, ladet euch zu Nebenaktivitäten ein oder überfallt zusammen einen Laden. Die Beute wird standardmäßig halbiert. Stellt euren Lieblingswagen in die Garage mit vier Plätzen, teilt Vorräte und ladet euch nach Hause ein.')),
    (t('Two sides of a mission','Eine Mission aus zwei Perspektiven'), t('Experimental story features cover objectives, phone calls, dialogue and checkpoints. When a sequence follows one lead, the guest can watch or return to free roam. Help compare both screens after the next cutscene.', 'Der experimentelle Story-Koop umfasst Ziele, Anrufe, Dialoge und Checkpoints. Bei einer Szene für nur eine Figur kann der Gast zuschauen oder frei weiterspielen. Helft uns, beide Ansichten nach der nächsten Zwischensequenz zu vergleichen.'))
   ]
   features = ''.join(f'<article><b>{label}</b><p>{copy}</p></article>' for label,copy in activities)
   warning = t('Known issues include passenger boarding, the map marker, performance in traffic and a possible freeze during revival in the companion test.', 'Bekannte Probleme betreffen den Einstieg als Beifahrer, den Kartenpunkt, die Leistung im Verkehr und einen möglichen Hänger beim Wiederbeleben im Begleitertest.')
   tests = f"""<section id="playtests"><h2>{t('What can we do together?', 'Was können wir zusammen machen?')}</h2><div class="duo">{features}</div><p>{warning}</p>
<div class="actions"><a href="{gh}link/blob/main/docs/ingame-tests.md">{t('In-game tests and status','Ingame-Tests und Status')}</a><a href="{gh}link/issues/new?template=playtest.md">{t('Report a result','Testergebnis melden')}</a></div></section>"""
   s = s.replace('<section id="start">', tests + '<section id="start">', 1)
  s = s.replace('<div class="actions">','<div class="actions"><a href="#collab">'+t('Collaborate','Mitmachen')+'</a>',1)
  # Keep the download as the first, highlighted action.
  import re
  s = re.sub(r'(<div class="actions">)(<a href="#collab">.*?</a>)(<a [^>]+>.*?</a>)',r'\1\3\2',s,count=1)
  s = s.replace('</main>',gallery(name,de,True)+invitation(name,de,True)+'</main>')
  (docs/path).write_text(s,'utf8')
 p=root/t('README.md','README.de.md')
 md=site.readme(t('en','de'))
 a=md.index('\n# ')
 b=md.index('\n## ',a)
 md=md[:a]+f"""
# {t('Luz · GTA VI mod manager and LuzHook SDK','Luz · GTA 6 Mod-Manager und LuzHook SDK')}

{t('Install once, then use **F3** to manage plugins or **F2** for the driving HUD. Adding a second player? Get **LuzLink** on both PCs and open **F4** in story mode.','Installiere Luz, verwalte Plugins mit **F3** und öffne das Fahr-HUD mit **F2**. Für zwei Spieler installiert ihr **LuzLink** auf beiden PCs und öffnet **F4** im Story-Modus.')}

**[↓ Windows x64 · 1.0.0-rc.2]({gh}/releases/tag/v1.0.0-rc.2)** · [LuzLink · {t('Co-op','Koop')}]({base+link}) · [LuzHook SDK ↓]({sdk}) · [C++ Plugins](docs/plugins.md)

> VODKA · GTA VI 1.0.2.1 · Story {t('mode only. Back up your saves before testing.','Modus. Sichere vor dem Test deine Spielstände.')}
"""+md[b:]
 marker = md.index('\n## ')
 md = md[:marker] + '\n' + section('Luz',de) + md[marker:]
 md = md.replace(' · [C++ Plugins](docs/plugins.md)', ' · [C++ Plugins](docs/plugins.md) · ['+t('Collaborate','Kooperation vorschlagen')+']('+gh+'/issues/new?template=collaboration.md)')
 p.write_text(md,'utf8')
(docs/'sitemap.xml').write_text('<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'+''.join('<url><loc>'+u+'</loc></url>\n' for u in urls)+'</urlset>\n','utf8')
