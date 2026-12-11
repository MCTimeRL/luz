# LuzHook: Konzept

Stand 2026-12-12, LuzHook 0.1.0. Entschieden am 2026-12-12: Wir forken ViceHook und bauen daraus LuzHook, mit voller
Kontrolle und unserem eigenen Ökosystem. Übernommen wird nur, was die Luz-Familie braucht.

## 1. Was LuzHook ist

Ein Repository, ein Build, eine Version für alles, was zur Luz-Familie gehört:

| Teil | Datei | Aufgabe |
|---|---|---|
| **LuzHook** | `mods\LuzHook.dll` | Spiel finden, Natives binden, Plugin-Skripte im Skript-Thread des Spiels ausführen, Plugins aus `mods\Luz` laden und neu laden, Eingabe, Overlay, Spawnen |
| **Luz** | `mods\Luz\Luz.asi` | Mod-Manager (F3): Mods an/aus, Einstellungen aus Manifesten, Profile, Tastenkonflikte, sicherer Start |
| **LuzMenu** | `mods\Luz\LuzMenu.asi` | Trainer (F2), Tab für Tab; ersetzt ViceMenu |
| **luzui** | (Bibliothek) | das Aussehen: Glas-Karte, Neon, Kit; Luz und LuzMenu zeichnen damit |
| **luzcore** | (Bibliothek) | Mods, Manifeste, Einstellungsdateien, Profile; ohne Spiel testbar |

Der Ordner im Spiel:

```
mods\
  LuzHook.dll          lädt der Layer (VODKA, larp, VIctory ...)
  worldsmith.dll       andere Layer-Mods; Luz listet sie
  Luz\                 unser Zuhause; der Layer schaut hier nie hinein
    Luz.asi, LuzMenu.asi, *.asi      Plugins, nur LuzHook lädt sie
    *.luz.json                       Manifeste aller Mods, auch der Layer-DLLs und von LuzHook selbst
    LuzHook.log
    settings\                        LuzHook.ini, Luz.ini, LuzMenu.ini, profiles.txt, session.txt
    dev\                             nur im Dev-Modus: Konsole, Tracer
```

Warum ein eigener Ordner: Layer wie VODKA laden jede `.asi` direkt in `mods` selbst und kennen nur `ViceHook.dll` als
Host. Unsere Plugins in `mods\Luz` lädt deshalb nur LuzHook, genau einmal, und kann sie jederzeit neu laden.

## 2. Was wir von ViceHook genommen haben, und was nicht

| Übernommen | Weggelassen |
|---|---|
| Kern: Spiel finden (alle Layer), Natives per ID binden, Skript-Fibers im Spiel-Tick, Fehler-Schutz pro Native | Lua-Modloader, Lua-Vorlage, Garage-Beispiel (~20 000 Zeilen) |
| Eingabe: Tastatur, XInput, SDL3-Pads der Layer, Eingabe vom Spiel fernhalten | ViceMenu (LuzMenu ersetzt es) mit Update-Check und chinesischen Texten |
| Overlay (für Benachrichtigungen; Luz und LuzMenu zeichnen selbst mit luzui) | Installer, Release-Werkzeuge, Branding und Issue-Vorlage von ViceHook |
| Spawnen, Waffen geben, Story-Geld, Story-Flow, Engine-Byte-Muster | Kompatibilität zu ViceHook-Plugins (sauberer Schnitt) |
| Hot Reload aus Schattenkopien, `pluginsReload`, Plugin-Liste | |
| Konsole und Tracer, jetzt nur im **Dev-Modus** | |
| NativeDB, Natives-Generator, die Listen (Fahrzeuge, Waffen, Orte, Wahrzeichen, Story, Tuning) | |
| Forschung: Spawnen, Geld/Looks/Bewegung, Spielermodell, Tuning-Teile | |
| Tests: selftest, reloadtest, overlaytest | |

Die Git-Historie von ViceHook und von Luz ist erhalten (Luz liegt per Subtree-Merge unter `luz/`). ViceHooks
Copyright bleibt in `LICENSE`, wie MIT es verlangt.

## 3. Eigenes API

- Präfixe: `LH_API`, `LH_BLOCK_*`, `LhPad`, `lh::invoke`, `lhLog`. Version: `getHookVersion()` liefert LuzHooks eigene
  Version (0.1.0).
- Neu: `getHomePath` (`mods\Luz`), `isDevMode`, dazu `pluginsReload`, `getPluginCount`, `getPluginInfo`.
- Zwei Wege zum Hook: gegen `LuzHook.lib` linken (Standard) oder die Exporte zur Laufzeit binden, wie Luz und LuzMenu
  (`LUZHOOK_RUNTIME`, `lh::g_native`). So bleibt ein Plugin ohne LuzHook geladen und tut nichts, statt abzustürzen.
- Läuft gleichzeitig ein echter ViceHook, bleibt LuzHook aus und sagt es im Log: Zwei Hooks im selben Tick wären
  ein Glücksspiel.

## 4. Wie wir weiterarbeiten

Der Ablauf im Detail steht in [workflow.md](workflow.md). Die Grundsätze:

1. **Eine Sache pro Commit**, immer mit `tools\test.ps1` grün. Commits ohne Claude-Zeile.
2. **Erst offline, dann im Spiel.** Logik ohne Spiel kommt in testbare Teile (luzcore, `player.h`, Parser); die
   Karten werden offline gerendert (`uishot`, `menushot`) und angeschaut. Dann im Spiel unter VODKA.
3. **Kein Release ohne Spieltest.** Die Release-Notes sagen, was wo im Spiel lief.
4. **Versionen:** LuzHook, Luz und LuzMenu tragen eigene Nummern, das Repository hat eine Release-Version (die von
   LuzHook). Jede Version steht im Changelog.
5. **ViceHook beobachten, nicht folgen:** `tools\upstream.ps1` zeigt, was ViceHook in den übernommenen Teilen Neues
   hat (Fixes, neue Engine-Muster, neue Forschung). Wir übernehmen gezielt per `git cherry-pick -n`, dann
   `tools\port_upstream.py` für die Namen, Build, Tests. Kein automatischer Merge: Ihr Lua und ihr ViceMenu
   interessieren uns nicht, ihre Fixes am Kern schon.

## 5. Wie wir neue Funktionen finden

Das Spiel hat rund 6 800 Natives, davon sind gut 4 700 noch unbenannt. Neue Funktionen kommen aus vier Quellen,
in dieser Reihenfolge:

| Quelle | Wie | Beispiel |
|---|---|---|
| **1. Benannte Natives** | `natives.h` (NativeDB) durchsuchen: Name, Parameter, Vertrauen. In der Konsole aufrufen und sehen, was passiert. | `SET_PLAYER_INVINCIBLE`, `SET_CLOCK_TIME` |
| **2. Was das Spiel selbst tut** | Tracer: `trace NAME` protokolliert die Aufrufe der Spielskripte mit Argumenten; `trace count` zählt alle Natives ein paar Sekunden lang, während man im Spiel die Handlung macht. | Welche Natives laufen, wenn das Spiel Geld gutschreibt |
| **3. Werte suchen** | `trace find V1 V2 ...` hängt sich an jedes Native und meldet, welches einen bekannten Wert (Geldbetrag, Modell-Key, Koordinate) bekommt oder liefert. | Das Native finden, das den Bargeldstand liest |
| **4. Engine statt Natives** | Wo kein Native reicht: Funktionen der Engine per Byte-Muster (`src/patterns.cpp`), erforscht am Dump mit dem selftest; SpawnLab für Versuche im Spiel. | Spawnen (Pin/Unpin), Story-Cheats |

Jeder Fund wird festgehalten:

- **Notiz** in `docs/research/<thema>.md`: was gefunden wurde, wie, mit welchem Build, Status (vermutet / im Spiel
  bestätigt). Unbenannte Natives, die wir benennen, kommen mit Begründung dorthin.
- **Konsolen-Protokoll:** `mods\Luz\dev\LuzConsole.log` hält jeden Versuch fest; Skripte für wiederholbare Versuche in
  `LuzConsole.run`.
- **Erst dann Code:** Ein Fund wird zur Funktion in LuzMenu (oder zu einem Export in LuzHook, wenn mehrere Plugins ihn
  brauchen).

## 6. Fahrplan

| Version | Was |
|---|---|
| **0.1** (jetzt) | LuzHook aus ViceHook, Luz 0.4 und LuzMenu 0.1 (Spieler-Tab) in einem Repo; Dev-Modus; Installer |
| 0.2 | LuzMenu: Waffen-Tab; ein einzelnes Plugin laden und entladen (Luz schaltet, ohne alle neu zu laden) |
| 0.3 | LuzMenu: Fahrzeug- und Spawn-Tab (Listen aus `data/lists`) |
| 0.4 | LuzMenu: Teleport (Orte, Wahrzeichen, Wegpunkt), Welt (Zeit, Wetter, Verkehr) |
| 0.5 | LuzMenu: Story-Tab (Flow); Benachrichtigungen im luzui-Look statt ViceHooks Overlay |
| später | eigenes SDK-Paket für fremde Plugins, Manifeste für verbreitete Mods, GitHub-Releases |

## 7. Offen

- Das GitHub-Repository `acuteflower/luzhook` anlegen (kein Fork-Button: Dein Konto hat schon einen Fork von
  ViceHook). Dann `git remote add origin ...` und `git push -u origin main`.
- `dev\luz` (das alte Luz-Repo) ist jetzt unter `luz/` hier drin und kann weg, sobald du willst.
- Die alten ViceHook-Branches (`lang-tables`, `plugin-api`, `menu-live-ini`) und der Stash in `dev\vicehook` werden
  nicht mehr gebraucht; die offenen PRs bei ViceHook kannst du schließen oder stehen lassen.
