# LuzMenu: Konzept

Stand 2026-12-11. Schritte 1 bis 5 sind gebaut und offline getestet (siehe „Stand“ am Ende); im Spiel getestet ist
LuzMenu noch nicht.

LuzMenu ist der Trainer der Luz-Familie: dieselbe Glas-Karte, dasselbe Neon, dieselbe Bedienung wie Luz. Luz
verwaltet die Mods, LuzMenu verändert das Spiel. Beide laufen als Plugins von LuzHook, unserem eigenen Hook
(seit 2026-12-12, ein Fork von ViceHook 0.9.0, auf das reduziert, was wir brauchen: [../../docs/luzhook-konzept.md](../../docs/luzhook-konzept.md)).
LuzMenu ersetzt ViceMenu Tab für Tab.

## Gemeinsames Erscheinungsbild

**F3 → Luz → Erscheinungsbild** steuert die Darstellung von Luz und LuzMenu. Die Automatik nimmt die Stunde
aus dem Spiel. Ab 5 Uhr erscheint das Morgenrot, ab 8 Uhr der Tag, ab 17 Uhr Vice Sunset, ab 20 Uhr das Abendrot
und ab 23 Uhr die Nacht. Ohne Spielzeit bleibt Vice Sunset aktiv. Alle fünf Motive sind auch direkt wählbar.

Die Startwerte sind 20 % Transparenz, 45 % Hintergrundunschärfe und 65 % Neonstärke. Der Glasregler mischt den
weichgezeichneten Windows-Hintergrund bei. Ohne Unterstützung bleibt die Fläche durchscheinend. „Weniger Bewegung“
stoppt das Gleiten und die Animationen der Skyline. Hinweistöne sind zunächst aus. Das Startbanner erscheint einmal
pro Sitzung und lässt dem sicheren Start den Vorrang.

**F3 → Mods** zeigt Versionen aus dem Manifest, eigene Logos und farbige Kürzel. Num 4 oder Links heftet den Mod
als Favoriten an und löst ihn wieder. **F3 → Verlauf** enthält die letzten 32 Ereignisse der Sitzung. Gleiche
Meldungen innerhalb von 3,2 Sekunden werden zusammengefasst.

**F2 → HUD** bietet einen Rundtacho und eine kompakte Digitalanzeige. Der Streckenzähler beginnt beim Wechsel
zwischen Fahrzeug und Fußweg neu. Wahlweise verschwindet der Tacho zu Fuß. Die Anzeigen für Gesundheit und
Ausdauer, Koordinaten mit Kompass, FPS mit Verlauf, Fahndungsdauer und angeheftete Werte sind einzeln zuschaltbar.
Bei Platzmangel unter Meldungen wird der Rundtacho vorübergehend kompakt. Alle HUD-Elemente sind anfangs aus.

## 1. Reihenfolge

| Schritt | Was | Ergebnis |
|---|---|---|
| 1 | CI-Fehler im Übersetzungs-PR | erledigt: die deutsche Tabelle kennt die Texte von 0.6.1 |
| 2 | ~~ViceHook-PRs~~ | überholt: B (Plugin-Liste, `pluginsReload`) steckt in LuzHook; C betraf ViceMenu, das LuzHook nicht mehr hat |
| 3 | Gemeinsame UI-Bibliothek `luzui` | erledigt: `src/ui/style.h`, `kit.*`, `cardlock.*`; Luz zeichnet damit, Bilder byte-gleich |
| 4 | LuzMenu-Gerüst | erledigt: `LuzMenu.asi`, Brücke, Tabs mit Symbolen, Live-Status, `LuzMenu.ini` live, Manifest |
| 5 | **Tab „Spieler“, vollständig** (Abschnitt 5) | gebaut, offline getestet; **im Spiel testen fehlt** |
| 5b | **Tab „Spieler“, Entwurf 2** (Abschnitt 5): voll variabel, Anheften, aufgeräumt | Stufe A (LuzMenu 0.2) und B (0.3) gebaut, offline getestet; A läuft im Spiel, **B im Spiel testen fehlt**; C: Forschung, mit dem Forschungsagenten (docs/forschungsagent.md) |
| 6 | Weitere Tabs, einer nach dem anderen | Waffen, Fahrzeug, Spawnen, Teleport, Welt, Story; jeder wird erst geplant, dann gebaut |

## 2. Der Hook

Überholt am 2026-12-12: Statt PRs an ViceHook haben wir LuzHook, einen eigenen Hook (Fork von ViceHook 0.9.0). Was
die PRs B bis D wollten, ist dort eingebaut oder kommt dort direkt hinein: `pluginsReload`, die Plugin-Liste, später
ein einzelnes Plugin laden und entladen. Der Plan dazu: [../../docs/luzhook-konzept.md](../../docs/luzhook-konzept.md).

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

Luz und LuzMenu teilen sich eine leicht durchsichtige, nachtblaue Karte. Der Himmel im Kopfbereich
verläuft von Violett zu Koralle. Die Liste lässt mehr von der Spielwelt durchscheinen als der Textbereich unten.
Die Auswahl hat einen hellen Verlauf mit dunkler Schrift. Eine schmale Leiste rechts zeigt die Scrollposition.

- **Kopf** mit dem Neon-Schriftzug „luz“ und der Kennzeichnung „MENÜ“ oder „MANAGER“. Die Skyline mit
  Palmen und tief stehender Sonne wird beim Aufbau des Renderers für die aktuelle Auflösung gezeichnet.
  Rechts zeigt Luz die Zahl aktiver Mods. LuzMenu zeigt dort Charakter, Gesundheit, Fahndungssterne und Bargeld.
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
- **Rückmeldungen** erscheinen unter der Beschreibung oder bei geschlossener Karte oben rechts.
  Ein mintgrüner Haken bestätigt eine Aktion, ein korallrotes Kreuz kennzeichnet einen Fehler. Warnungen
  tragen ein gelbes Ausrufezeichen, Hinweise ein lilafarbenes Info-Symbol und angeheftete Werte eine
  pinke Stecknadel. LuzHook nutzt für allgemeine Hinweise unten links denselben Stil.

## 5. Tab „Spieler“, Entwurf 2 (2026-12-12)

Was Version 0.1 hat (Entwurf 1, so gebaut), steht in Abschnitt 8. Entwurf 2 folgt deinen Vorgaben vom 2026-12-12:
**alles voll variabel** statt fester Werte, **aufgeräumt** (der Tab handelt nur von dir), und **wirklich besondere
Sachen**. Was nicht zu „dir“ gehört, wandert grob in spätere Tabs (Abschnitt 6).

### 5.1 Bedienung, die überall gilt

| Was | Wie |
|---|---|
| **Feine Regler** | Num 4 / 6 ändern in kleinen Schritten; gedrückt halten wird immer schneller (1, 10, 100). Jeder Regler hat eine Spannweite statt Stufen, zum Beispiel Lauftempo x0.50 bis x5.00 in Schritten von 0.05. |
| **Zahl eintippen** | Auf einem Regler die Ziffern tippen, Enter übernimmt, Esc verwirft. 1250 $ oder x1.85 genau, ohne Hinschieben. |
| **Der Wert des Spiels** | Jeder Regler zeigt mit einem feinen Strich, wo der Standard des Spiels liegt. Entf setzt die Zeile darauf zurück. |
| **Live-Regler** | Gesundheit, Ausdauer, Fahndung und Bargeld zeigen den Wert aus dem Spiel, solange du nichts änderst. Du siehst ihn fallen und steigen. Ändern setzt ihn einmal. |
| **Anheften** (das Besondere) | Num 5 auf einem Live-Regler heftet den Wert an: Das Spiel kann ihn nicht mehr ändern. Gesundheit angeheftet auf voll, Ausdauer angeheftet, Fahndung angeheftet auf 0 Sterne (das ist „Nie gesucht“) oder auf 3 Sterne (eine Jagd, die nicht endet). Ein pinker Pin zeigt es. So werden fünf alte Schalter zu einer einzigen Idee. |
| **Eigene Taste pro Zeile** | Num 5 lange halten bindet eine Taste an die Zeile (Schalter umlegen, Aktion auslösen, Anheften umschalten). Luz prüft Konflikte wie bei allen Tasten. |

### 5.2 Die Zeilen

Grundlage: **bekannt** heißt in ViceMenu oder LuzMenu schon im Spiel gelaufen; **prüfen** heißt, das Native ist
benannt und naheliegend, aber noch nicht im Spiel aufgerufen (ein Abend im Dev-Modus); **Forschung** heißt, es fehlt
noch ein Stück (siehe 5.4).

| Abschnitt | Zeile | Bedienung | Grundlage |
|---|---|---|---|
| **Zustand** | Gesundheit | Live-Regler 0 bis Höchstwert, anheftbar | bekannt (`GET/SET_ENTITY_HEALTH`) |
| | Höchstgesundheit | Regler 50 % bis 500 % des Spielwerts | prüfen (`SET_PED_MAX_HEALTH`) |
| | Selbstheilung | Regler x0 bis x20 (x0: heilt nie von selbst) | prüfen (`SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER`) |
| | Ausdauer | Live-Regler, anheftbar (angeheftet: unendlich) | bekannt (`_RESTORE_PED_STAMINA`), Live-Wert prüfen |
| | Ausdauer-Verbrauch | Regler 0 % bis 300 % | prüfen (`_SET_STAMINA_DEPLETION_MULTIPLIER`) |
| | Vitalwerte › | Unterseite: sechs Live-Regler, jeder anheftbar | bekannt (`VI_GET/SET_PED_VITAL`); ihre Namen: Forschung |
| | Alles auffüllen | Aktion: Gesundheit, Ausdauer, Vitalwerte voll | bekannt |
| | Sauber machen | Aktion: Blut, Schmutz und Nässe weg | prüfen (`CLEAR_PED_BLOOD_DAMAGE`, `_ENV_DIRT`, `_WETNESS`) |
| **Schutz** | Unverwundbar | Schalter | bekannt |
| | Schutz vor › | Unterseite: Kugeln, Feuer, Explosionen, Stürze, Nahkampf, Ertrinken, jedes einzeln | Forschung (`SET_ENTITY_PROOFS`, welche Bits) |
| | Schaden, den du nimmst | Regler 0 % bis 300 % | Forschung (`_SET_PLAYER_DEFENSE_TYPE_MODIFIER`) |
| | Umfallen | Auswahl: wie im Spiel, nur bei harten Treffern, nie | „nie“ bekannt; die Mitte: Forschung (`SET_RAGDOLL_BLOCKING_FLAGS`) |
| | **Gleiten** | Regler: höchste Fallgeschwindigkeit, aus bis 2 m/s | prüfen (Schub nach oben, wie beim Supersprung). Jeder Sturz wird sanft, auch ohne Unverwundbar. |
| **Bewegung** | Lauftempo | Regler x0.50 bis x5.00 | bekannt bis x3; darüber prüfen (Schub statt `SET_PED_MOVE_RATE_OVERRIDE`, das laut Forschung über 1.15 abschneidet) |
| | Schwimmtempo | Regler x1 bis x5 | prüfen (Schub, solange `IS_PED_SWIMMING`) |
| | Sprungkraft | Regler x1 bis x10 (ersetzt „Supersprung“) | bekannt (Supersprung ist derselbe Schub) |
| **Auffallen** | Fahndung | Live-Sterne 0 bis 5, anheftbar (ersetzt „Nie gesucht“) | bekannt |
| | Höchste Fahndung | Sterne-Regler, Spiel: 5 | bekannt (`SET_MAX_WANTED_LEVEL`) |
| | Wie schnell gesucht | Regler 0 % bis 300 % | prüfen (`SET_WANTED_LEVEL_DIFFICULTY`) |
| | Wer dich ignoriert | Auswahl: niemand, die Polizei, alle (ersetzt zwei Schalter) | bekannt |
| | **Sichtbarkeit** | Regler 0 % bis 100 % (0 %: unsichtbar, dazwischen ein Geist) | prüfen (`SET_ENTITY_ALPHA`) |
| **Geld** | Bargeld | Live-Anzeige; Betrag eintippen setzt ihn genau | Forschung (5.4); bis dahin nur Anzeige |
| | Bank | Live-Anzeige (der zweite Zähler im HUD) | Forschung |
| | +250.000 $ | Aktion (Geld-Cheat des Spiels) | bekannt; füllt laut Forschung nur bis zum Platz in der Tasche |
| **Aussehen** | Outfit | Auswahl der Outfits des Charakters | Forschung (`_SET_PERSCHAR_OUTFIT`) |
| | Modell | Liste aller 1 032 Menschen, mit Suche | Forschung (`SET_PLAYER_MODEL`, docs/research/player-model.md) |
| | Nässe | Regler 0 % bis 100 % | prüfen (`_SET_PED_WETNESS_AMOUNT`) |
| **Sets** | Spieler-Sets | Den ganzen Tab unter einem Namen speichern („Erkunden“, „Chaos“, „Story normal“) und wechseln, im Tab oder per Taste | nur LuzMenu, kein Spiel nötig |
| | Zurücksetzen | Aktion: alles auf die Werte des Spiels | bekannt |

### 5.3 Raus aus dem Spieler-Tab

| Zeile | Wohin (grob, wird später entschieden) |
|---|---|
| Festhalten | Spaß |
| Hochschleudern | Spaß |
| Anderen Charakter herholen | Story |
| Nie gesucht, Polizei ignoriert dich, Alle ignorieren dich, Unendlich Ausdauer, Supersprung, Rennen | aufgegangen in Anheften, „Wer dich ignoriert“, Sprungkraft, Lauftempo |

### 5.4 Forschung dafür (Dev-Modus, docs/workflow.md)

1. **Vitalwerte benennen:** In der Konsole `VI_GET_PED_VITAL me 0` bis `5` lesen, dann im Spiel essen, rennen, schlafen,
   verletzt werden und sehen, welcher Wert sich bewegt.
2. **Schutz-Bits:** `GET_ENTITY_PROOFS me` mit Unverwundbar an und aus lesen; dann einzelne Bits mit `SET_ENTITY_PROOFS`
   setzen und von einem Dach springen, Feuer, eine Granate.
3. **Bargeld setzen:** Mit `trace find <Bargeld>` beim Kaufen und Ausrauben sehen, welches Native oder welcher
   Skript-Schritt den Betrag schreibt. Dazu der zweite Zähler (Bank, Container `0x33D93B8C`).
4. **Outfit und Modell:** `_GET_PERSCHAR_OUTFIT` für Jason und Lucia lesen; `SET_PLAYER_MODEL` nach den Schritten in
   docs/research/player-model.md, auf einer Kopie des Spielstands.
5. **Schaden-Regler:** `_SET_PLAYER_DEFENSE_TYPE_MODIFIER` mit 0 und 2 probieren, Schaden von einem Polizisten vergleichen.

### 5.5 Reihenfolge

| Stufe | Was | Braucht |
|---|---|---|
| A | Bedienung aus 5.1 (feine Regler, eintippen, Spielwert, Live-Regler, Anheften) und alle Zeilen mit „bekannt“; aufräumen nach 5.3 | nichts, sofort |
| B | Alle Zeilen mit „prüfen“ | ein Test-Abend im Dev-Modus |
| C | Alle Zeilen mit „Forschung“ | die Funde aus 5.4 |
| D | Spieler-Sets, eigene Taste pro Zeile | A |

Eine Zeile, deren Grundlage im Spiel nicht hält, kommt nicht in den Tab: lieber weniger, dafür alles echt.

**Stufe A gebaut (2026-12-12, LuzMenu 0.2):** die Bedienung aus 5.1 (ohne eigene Taste pro Zeile, die kommt mit D)
und diese Zeilen: Gesundheit, Ausdauer, Vitalwerte (Unterseite), Alles auffüllen; Unverwundbar, Umfallen; Lauftempo,
Sprunghöhe; Fahndung, Höchste Fahndung, Wer dich ignoriert, Sichtbarkeit; Bargeld, +250.000 $; Zurücksetzen.
Abweichungen und was im Spiel zu prüfen ist:

- **Lauftempo** geht bis x3 (bekannt). Über x3 und unter x1 ist Stufe B; unter x1 ist schon einstellbar, aber ungeprüft.
- **Ausdauer** lässt sich nur anheften (voll), nicht setzen. Der Live-Wert kommt von `_GET_PED_STAMINA`, einem Namen
  aus dritter Hand: Zeigt die Zeile „–“ oder Unsinn, ist er falsch.
- **Sichtbarkeit** 0 % und 100 % sind bekannt, dazwischen (`SET_ENTITY_ALPHA`) ist ungeprüft.
- **Umfallen** hat zwei Einstellungen (wie im Spiel, nie); die mittlere kommt mit der Forschung.
- **Sprunghöhe** erkennt einen Sprung an `IS_PED_JUMPING` oder, wo das nie wahr wird (larp, also wohl auch VODKA), an
  der Leertaste kurz vor dem Abheben. Mit dem Controller unter larp springt sie deshalb noch nicht höher.
- Gehalten wird wie vorher: jedes Bild (Tempo, angeheftete Gesundheit, Fahndung bei 0) oder jede halbe Sekunde.

**Stufe B gebaut (2026-12-12, LuzMenu 0.3):** Höchstgesundheit, Selbstheilung, Ausdauer-Verbrauch, Sauber machen;
Gleiten; Lauftempo bis x5, Schwimmtempo; Wie schnell gesucht. Im Spiel zu prüfen:

- **Höchstgesundheit:** `SET_PED_MAX_HEALTH` relativ zum Höchstwert beim ersten Ändern; ob die Gesundheitsleiste mitgeht.
- **Selbstheilung, Ausdauer-Verbrauch, Wie schnell gesucht:** die Natives sind benannt (zwei davon aus dritter Hand),
  aber nicht im Spiel aufgerufen. Wirkt eins nicht, fliegt die Zeile wieder raus.
- **Gleiten** bremst den Fall jedes Bild auf höchstens 40 m/s (1 %) bis 2 m/s (100 %); die Fallgeschwindigkeit misst
  LuzMenu selbst aus der Position, weil es kein Native dafür gibt.
- **Schwimmtempo** schiebt in Blickrichtung, solange du schwimmst und dich bewegen willst (`IS_PED_SWIMMING`,
  `GET_PED_DESIRED_MOVE_BLEND_RATIO`). Die Grundgeschwindigkeit (0,9 m/s je Stufe Gehen, Rennen, Sprinten) ist
  geschätzt.
- **Lauftempo** über x3: ob `SET_PED_MOVE_RATE_OVERRIDE` so weit geht; sonst kommt ein Schub dazu.
- **Nässe** (Aussehen) ist noch nicht drin: kommt mit dem Abschnitt Aussehen in Stufe C.

**Erste Funde im Spiel (VODKA, 2026-12-12):**

- **Ausdauer lesen geht:** `_GET_PED_STAMINA` / `_GET_PED_MAX_STAMINA` gaben 61,2 / 61,2 (LuzHook.log).
- **Vitalwerte gibt es unter VODKA nicht:** `VI_GET_PED_VITAL` gab für jeden Index -1. Der Handler (über
  `tools/native_handler.py`, Engine-Funktion `0x2B84B60`) kennt nur die Indizes 0 bis 5. Er holt über das Feld `+0x9C`
  des Peds einen Datensatz, die Vitalwerte liegen dort ab `+0x188` in Schritten von 24 Bytes. Ist der Zeiger bei
  `+0x10` eines Platzes leer, gibt er -1 zurück: Der Platz ist nicht angelegt. Die Unterseite bleibt deshalb zu
  und zeigt „nicht aktiv“, solange kein Wert kommt. Wer die Plätze anlegt, ist Forschung (Agent, Priorität A1).

**Fertig heißt:** Jede Zeile ist im Spiel unter VODKA getestet (an, aus, nach dem Neuladen, nach dem Laden eines
Spielstands, im Auto, in einer Mission), Englisch und Deutsch, Render-Bilder von jeder Ansicht, und das
Zurücksetzen stellt nachweislich den Zustand des Spiels wieder her.

## 6. Die weiteren Tabs (grob, wird später entschieden)

1. **Waffen:** Waffen nach Kategorie, alle Waffen, Munition, Schaden als Regler, Explosivmunition.
2. **Fahrzeug:** Reparieren, unzerstörbar, Aussehen (Lack, Felgen, Neon); Vorschau am Fahrzeug selbst.
3. **Spawnen:** Fahrzeuge, Menschen, Objekte mit Suche, Favoriten und der halbdurchsichtigen Vorschau in der Welt.
4. **Orte:** Wegpunkt, gespeicherte Orte, bekannte Orte mit Kartenausschnitt als Vorschau.
5. **Welt:** Zeit, Wetter, Verkehr, Passanten, Zeitlupe als Regler.
6. **Story:** was ViceMenus Story-Seite kann, mit klaren Warnungen; den anderen Charakter herholen.
7. **Spaß:** Hochschleudern, Festhalten und was an Spielereien dazukommt.
8. **Einstellungen:** Tasten, Sprache, was beim Start an ist.

## 7. Offene Fragen an dich

Entschieden (2026-12-11): LuzMenu wird ein eigenes Plugin, `LuzMenu.asi`, mit eigener Taste (**F2**), nicht ein Teil
von Luz. Es **ersetzt ViceMenu**: LuzHook bringt kein ViceMenu mehr mit.

## 8. Stand (2026-12-11)

**Gebaut:**

- `luzui` (`src/ui`): Stil (Farben, Schriften, Maße, Bewegung), `Kit` (Karte, Tabs, Liste mit Band und Blättern,
  Schalter, Regler, Auswahl, Tasten-Chip, Detailbereich, Fußzeile, Toast), `CardLock` (immer nur eine Karte: Luz und
  LuzMenu schließen sich gegenseitig). Luz zeichnet damit; alle zehn `uishot`-Bilder sind byte-gleich wie vorher.
- `LuzMenu.asi` (`src/plugin/luzmenu.cpp`, `src/menu`): eigenes Skript (Natives nur dort, `game.cpp`), Zeichnen auf
  dem Render-Thread (`menu.cpp`), dazwischen `Shared` (Schalter als Atomics, Aktionen als Warteschlange, Momentaufnahme
  des Spiels). Natives über LuzHooks `sdk/inc/natives.h`, zur Laufzeit gebunden (`LUZHOOK_RUNTIME`): wie Luz
  ohne `LuzHook.lib`.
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
  niemand kennt. LuzMenu probiert naheliegende Namen und schreibt einen unbekannten Hash einmal ins `LuzHook.log`;
  mit dem Wert aus dem Log tragen wir ihn in `characterOf` (`src/menu/player.h`) ein.
- Ob LuzHook die Natives und `blockGameKey` hergibt, steht im Log („LuzMenu: ready …“).
