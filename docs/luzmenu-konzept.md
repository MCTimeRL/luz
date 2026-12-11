# LuzMenu: Konzept

Stand 2026-12-11. Schritte 1 bis 5 sind gebaut und offline getestet (siehe „Stand“ am Ende); im Spiel getestet ist
LuzMenu noch nicht.

LuzMenu ist der Trainer der Luz-Familie: dieselbe Glas-Karte, dasselbe Neon, dieselbe Bedienung wie Luz. Luz
verwaltet die Mods, LuzMenu verändert das Spiel. Beide laufen als ViceHook-Plugins. Einen eigenen Hook bauen wir
nicht: Was uns fehlt, kommt als PR zu ViceHook.

## 1. Reihenfolge

| Schritt | Was | Ergebnis |
|---|---|---|
| 1 | CI-Fehler im Übersetzungs-PR | erledigt: die deutsche Tabelle kennt die Texte von 0.6.1 |
| 2 | ViceHook-PRs (Abschnitt 2) | B und C gepusht, auf `v0.7` (jetzt 0.8.0) neu aufgesetzt; PRs öffnest du |
| 3 | Gemeinsame UI-Bibliothek `luzui` | erledigt: `src/ui/style.h`, `kit.*`, `cardlock.*`; Luz zeichnet damit, Bilder byte-gleich |
| 4 | LuzMenu-Gerüst | erledigt: `LuzMenu.asi`, Brücke, Tabs mit Symbolen, Live-Status, `LuzMenu.ini` live, Manifest |
| 5 | **Tab „Spieler“, vollständig** (Abschnitt 5) | gebaut, offline getestet; **im Spiel testen fehlt** |
| 6 | Weitere Tabs, einer nach dem anderen | Waffen, Fahrzeug, Spawnen, Teleport, Welt, Story; jeder wird erst geplant, dann gebaut |

## 2. Die ViceHook-PRs

Der Autor arbeitet gerade auf `v0.7` (Tasten-Seite, Hotkeys, Engine-Funktionen per Byte-Muster). Unsere PRs
setzen deshalb auf `v0.7` auf, nicht auf `main`, und jeder PR macht genau eine Sache.

| PR | Inhalt | Wofür |
|---|---|---|
| A (offen) | Deutsche Übersetzung | Sobald `v0.7` in `main` ist, braucht die Tabelle die neuen Texte (Tasten-Seite, Über). Das prüft `langcheck`, und ich ergänze sie dann. |
| B | `pluginsReload()`, `getPluginCount()`, `getPluginInfo(i, ...)` als Exports | Luz lädt Plugins neu, ohne für dich Einfg zu drücken, und sieht, welche Plugins wirklich laufen und welche beim Laden gescheitert sind. Das ist klein, ohne Risiko und leicht anzunehmen. |
| C | ViceMenu liest `ViceMenu.ini` neu, wenn sie sich ändert | ViceMenu-Einstellungen aus Luz wirken sofort. Der Code ist fertig und liegt beiseite (`git stash`); er wird auf `v0.7` übertragen. |
| D (später) | Ein einzelnes Plugin laden und entladen | Der große Wunsch aus dem Issue-Entwurf. Er braucht Absprache mit dem Autor (Fibers, Keyboard-Handler, Shadow-Kopien), deshalb erst das Issue posten, dann bauen. |

Vor B empfehle ich, den Issue-Entwurf (`docs/vicehook-issue-plugin-api.md`, auf B bis D gekürzt) zu posten. So
weiß der Autor, wohin es geht, und B ist dann der erste kleine Schritt dazu. Posten musst du ihn unter deinem Konto.

## 3. Wie Luz und LuzMenu zusammenspielen

**Zwei Plugins, ein Aussehen.** `Luz.asi` (Mods) und `LuzMenu.asi` (Trainer) sind getrennt, damit jedes für sich
an- und abschaltbar ist und LuzMenu auch ohne Luz läuft. Beide nutzen dieselbe Bibliothek `luzui`, sehen deshalb
gleich aus und bedienen sich gleich.

- **Immer nur eine Karte:** Öffnet sich die eine, schließt die andere (ein gemeinsames Signal im Spielprozess).
  Wechseln geht über ihre Tasten: F3 Luz, F2 LuzMenu (frei wählbar; Luz warnt bei Konflikten).
- **Luz kennt LuzMenu:** Ein Manifest `LuzMenu.luz.json` mit `"applies": "live"`. LuzMenus Einstellungen (Tasten,
  Sprache, was beim Start an ist) sind damit auch in Luz einstellbar, und LuzMenu liest seine INI selbst live.
- **Später auch zusammen:** Wer will, bekommt LuzMenus Tabs direkt in Luz (ein Fenster für alles). Das geht über
  eine kleine Schnittstelle zwischen den beiden und kommt erst, wenn beide stabil sind.

**Die Brücke zwischen Spiel und Oberfläche.** Natives (die Funktionen des Spiels) dürfen nur im Skript des Plugins
laufen, gezeichnet wird auf dem eigenen Render-Thread von `luzui`. Dazwischen liegen zwei Wege:

- **Aktionen nach unten:** Ein Schalter oder Regler legt einen Auftrag in eine Warteschlange, das Skript führt ihn
  im nächsten Frame aus.
- **Zustand nach oben:** Das Skript schreibt jeden Frame eine Momentaufnahme (Gesundheit, Fahndung, Bargeld,
  Charakter), die Oberfläche zeigt sie live.

So ruckelt nichts, und kein Native läuft je im falschen Thread.

## 4. Das Design von LuzMenu

Dieselbe Karte wie Luz: Nachtblau, Luz-Pink, der Neon-Schriftzug, das weiße Auswahlband und die Tasten-Hinweise
unten. Dazu kommt:

- **Kopf:** „luz“ in Neon, darunter klein „MENÜ“. Rechts statt „5 VON 6 AN“ der **Live-Status**: der Charakter
  (Jason oder Lucia), Gesundheit als dünner Balken, die Fahndungssterne, das Bargeld.
- **Tab-Leiste mit Symbolen:** Symbol und Name (Segoe Fluent Icons, Teil von Windows 11). Es sind mehr Tabs als
  Platz; die Leiste rollt mit, der aktive Tab bleibt sichtbar, und an den Rändern blenden die übrigen aus.
  Num 7 / Num 9 wechseln.
- **Abschnitte statt endloser Listen:** Jeder Tab ist in kurze Abschnitte gegliedert (Schutz, Polizei, Bewegung),
  jeder mit Überschrift.
- **Zusammengefasste Bedienelemente:** Kein Schalter plus getrennte Auswahl mehr. „Schnell rennen“ und „Renntempo“
  werden ein einziger Regler: Aus, x1.25 … x3. „Fahndung setzen“ wird ein Sternen-Regler, der sofort wirkt.
- **Detailbereich mit Vorschau:** Unter der Liste steht für jede Zeile, was sie tut, was sie nicht tut und worauf
  man achten sollte (zum Beispiel „Wirkt auch in Missionen“ oder „Bleibt beim Speichern nicht erhalten“). Dazu kommt
  eine Vorschau, die zur Zeile passt: Sterne beim Fahndungslevel, ein Tempo-Balken beim Rennen, der Betrag vorher
  und nachher beim Geld. Bei Spawnen und Fahrzeugen (spätere Tabs) wird die Vorschau das Objekt selbst sein,
  halbdurchsichtig vor dir in der Welt, bevor du es wirklich erzeugst.
- **Markierungen:** Ein kleiner pinker Punkt an Zeilen, die gerade wirken. Ein Bernstein-Hinweis an Zeilen mit
  Nebenwirkung (zum Beispiel Missions-Polizei). Eine Zeile „Alles zurücksetzen“ am Ende jedes Tabs.
- **Rückmeldung:** Aktionen (Heilen, Geld) zeigen eine kurze Meldung im Status unten. Bei geschlossenem Menü
  erscheint oben rechts derselbe kleine Toast wie bei Luz-Profilen.

## 5. Tab „Spieler“ (der erste, vollständig)

Was im Spiel funktioniert, wissen wir aus ViceMenu, das unter VIctory, larp und VODKA getestet ist. LuzMenu nutzt
dieselben Natives, ordnet und erklärt sie aber neu.

**Status (immer oben, live):** Charakter, Gesundheit und Werte (die sechs „Vitals“ des Spiels), Fahndungssterne,
Bargeld.

| Abschnitt | Zeile | Bedienung | Beschreibung im Detailbereich |
|---|---|---|---|
| Schutz | Unverwundbar | Schalter | Kein Schaden durch Schüsse, Stürze, Explosionen oder Feuer. Aus: wieder normal verwundbar. |
| | Heilen | Aktion | Gesundheit und alle Werte voll. Die Vorschau zeigt die Balken vorher und nachher. |
| | Nicht umfallen | Schalter | Treffer und Stöße werfen dich nicht um. |
| | Unsichtbar | Schalter | Du bist nicht zu sehen. Hinweis: Die Kamera zeigt trotzdem deinen Standort. |
| Polizei | Nie gesucht | Schalter | Fahndung bleibt bei 0, auch bei Verbrechen. Aus: die vorherige Höchststufe gilt wieder. |
| | Fahndungslevel | Sterne-Regler 0–5 | Setzt die Fahndung sofort. Gesperrt, solange „Nie gesucht“ an ist (dann mit Hinweis). |
| | Polizei ignoriert dich | Schalter | Polizisten reagieren nicht auf dich, auch wenn du gesucht wirst. |
| | Alle ignorieren dich | Schalter | Auch Passanten und Gangs reagieren nicht. |
| Bewegung | Unendlich Ausdauer | Schalter | Rennen, Schwimmen und Klettern ohne Erschöpfung. |
| | Rennen | Regler: Aus, x1.25, x1.5, x2, x2.5, x3 | Wie schnell du rennst. Die Vorschau zeigt das Tempo als Balken. |
| | Supersprung | Schalter | Viel höhere Sprünge, ohne Fallschaden bei der Landung. |
| | Festhalten | Schalter | Du bleibst, wo du bist; nichts kann dich bewegen. |
| | Hochschleudern | Aktion | Wirft dich 25 m in die Luft (mit Unverwundbar ein Spaß, ohne gefährlich). |
| Geld | Bargeld | Anzeige, live | Was du gerade hast. |
| | +250.000 $ | Aktion | Der Geld-Cheat des Spiels. Die Vorschau zeigt vorher → nachher. Hinweis: zählt in der Story. |
| Charakter | Anderen Charakter herholen | Aktion | Holt Jason oder Lucia (wer gerade nicht gespielt wird) zu dir. |
| | Zurücksetzen | Aktion | Schaltet alles in diesem Tab aus und stellt die Werte des Spiels wieder her. |

**Was beim Start an ist:** Jeder Schalter merkt sich seinen Zustand in `LuzMenu.ini` und ist beim nächsten Start
wieder an (wie in ViceMenu). Pro Zeile lässt sich das in den LuzMenu-Einstellungen abschalten.

**Schnellzugriff (Idee für später):** Jede Zeile bekommt per Taste einen eigenen Hotkey, zum Beispiel
„Unverwundbar an/aus“ auf F9. Die Konfliktprüfung von Luz deckt das mit ab.

**Fertig heißt:** Jede Zeile ist im Spiel unter VODKA getestet (an, aus, nach dem Neuladen, nach dem Laden eines
Spielstands, im Auto, in einer Mission), Englisch und Deutsch, Render-Bilder von jeder Ansicht, und das
Zurücksetzen stellt nachweislich den Zustand des Spiels wieder her.

## 6. Die weiteren Tabs (Reihenfolge zum Besprechen)

1. **Waffen:** Waffen nach Kategorie, alle Waffen, Munition, Explosivmunition, Ein-Schuss.
2. **Fahrzeug:** Reparieren, unzerstörbar, Aussehen (Lack, Felgen, Neon); Vorschau am Fahrzeug selbst.
3. **Spawnen:** Fahrzeuge, Menschen, Objekte mit Suche, Favoriten und der halbdurchsichtigen Vorschau in der Welt.
4. **Teleport:** Wegpunkt, gespeicherte Orte, bekannte Orte mit Kartenausschnitt als Vorschau.
5. **Welt:** Zeit, Wetter, Verkehr, Passanten, Polizei.
6. **Story:** was ViceMenus Story-Seite kann, mit klaren Warnungen.
7. **Einstellungen:** Tasten, Sprache, was beim Start an ist.

## 7. Offene Fragen an dich

Entschieden (2026-12-11): LuzMenu wird ein eigenes Plugin, `LuzMenu.asi`, mit eigener Taste (**F2**), nicht ein Teil
von Luz. Es **ersetzt ViceMenu nicht**: Beide laufen nebeneinander.

## 8. Stand (2026-12-11)

**Gebaut:**

- `luzui` (`src/ui`): Stil (Farben, Schriften, Maße, Bewegung), `Kit` (Karte, Tabs, Liste mit Band und Blättern,
  Schalter, Regler, Auswahl, Tasten-Chip, Detailbereich, Fußzeile, Toast), `CardLock` (immer nur eine Karte: Luz und
  LuzMenu schließen sich gegenseitig). Luz zeichnet damit; alle zehn `uishot`-Bilder sind byte-gleich wie vorher.
- `LuzMenu.asi` (`src/plugin/luzmenu.cpp`, `src/menu`): eigenes Skript (Natives nur dort, `game.cpp`), Zeichnen auf
  dem Render-Thread (`menu.cpp`), dazwischen `Shared` (Schalter als Atomics, Aktionen als Warteschlange, Momentaufnahme
  des Spiels). Natives über ViceHooks `natives.h` mit eigenem `nativecaller.h` (`third_party/vicehook-sdk`): wie Luz
  ohne `ViceHook.lib`.
- Tab „Spieler“ mit allen Zeilen aus Abschnitt 5, Tab „Einstellungen“ (Sprache, beim Start wiederherstellen, Taste).
  `LuzMenu\LuzMenu.ini` wird live gelesen (Änderungen aus Luz wirken sofort), `manifests/LuzMenu.luz.json` macht
  LuzMenu in Luz einstellbar.
- Tests: `coretest` (Daten, Manifest), `menushot` (rendert die Karte über ein ausgedachtes Spiel und prüft, was die
  Tasten tun: INI geschrieben, Fahndung angefragt, Sperre, Zurücksetzen, INI live).

**Abweichungen vom Entwurf:**

- „Was beim Start an ist“ gibt es als einen Schalter für alles, nicht pro Zeile.
- Supersprung verhindert Fallschaden nicht selbst; die Zeile sagt: mit Unverwundbar ohne.
- „Unsichtbar“ ohne den Kamera-Hinweis (nicht geprüft, also nicht behauptet).
- Die Tab-Leiste rollt, blendet an den Rändern aber noch nicht aus (mit zwei Tabs nötig erst später).
- „Alles zurücksetzen“ schaltet die Schalter des Tabs aus; das Spiel bekommt dabei seine Werte zurück. Eine gesetzte
  Fahndung bleibt.

**Offen, nur im Spiel prüfbar:**

- Jede Zeile unter VODKA: an, aus, nach dem Neuladen, nach dem Laden eines Spielstands, im Auto, in einer Mission.
- Der Charakter im Kopf: `VI_GET_PLAYER_CHARACTER_HASH` liefert einen Hash, dessen Werte für Jason und Lucia noch
  niemand kennt. LuzMenu probiert naheliegende Namen und schreibt einen unbekannten Hash einmal ins `ViceHook.log`;
  mit dem Wert aus dem Log tragen wir ihn in `characterOf` (`src/menu/player.h`) ein.
- Ob ViceHook `blockGameKey` hat (ab 0.7) und die Natives exportiert, steht im Log („LuzMenu: ready …“).
