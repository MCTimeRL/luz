# In-game gallery · Spielaufnahmen

**We welcome original screenshots.** [Send LuzLink captures](https://github.com/acuteflower/luzlink/issues/new?template=collaboration.md) or [share a Luz, LuzMenu or LuzHook shot](https://github.com/acuteflower/luz/issues/new?template=collaboration.md). Include the build, language, resolution, your preferred credit and permission to use the image on GitHub and the project website. Issues are public. Remove invite codes, addresses, overlays with account names and private chat first.

**Wir freuen uns über eure eigenen Aufnahmen.** Nennt Build, Sprache, Auflösung und den gewünschten Credit. Gebt bitte an, ob wir das Bild im Repository und auf der Website nutzen dürfen. Vor dem Upload private Daten, Einladungen und Namen ausblenden. Bei erkennbaren Mitspielern vorher die Zustimmung einholen.

## Aufnahmeplan

| Dateiname ohne Endung | Motiv |
|---|---|
| luzlink-host und luzlink-guest | Zwei echte PCs, gleicher Ort und Zeitpunkt, beide Figuren im Bild. Host und Gast getrennt aufnehmen. |
| luzlink-ride | Fahrer und Beifahrer im selben Auto. Perspektive wählen, in der beide sichtbar sind. |
| luzlink-session | F4-Karte im Spiel ohne Codes, IPs oder private Kontodaten. |
| luzhook-console | Konsole mit einem Beispiel-Plugin ohne private Pfade. |
| luz-mods | F3-Übersicht vor ruhigem Hintergrund. |
| luzmenu-drive | Tacho und HUD während einer Fahrt. |

Ideal sind 1920 × 1080 oder größer, gern auch Ultrawide. Pro Motiv eine Datei als JPG, PNG oder WebP. F9-Geist, Offline-Renderer und echte Zwei-PC-Sitzungen getrennt kennzeichnen. Für die Koop-Motive nur echte Sitzungen verwenden.

## Publishing approved shots

Add reviewed files beside this guide. Match the names in [shots.json](shots.json), edit both captions to match the actual capture and add the agreed credit. Missing slots stay hidden. Check both player perspectives together before publishing. From the Luz repository root with Python and Pillow installed, run

```powershell
python brand/site/publish.py
python brand/site/community.py ../luzlink
```

The first command rebuilds the site and Luz READMEs. The second updates only the marked gallery and collaboration sections in the two LuzLink READMEs. Adjust the sibling path if necessary. Publish Luz first so that the images are available when the LuzLink README links go live.
