<p align="center"><img src="docs/brand/hero-luz.png" alt="Luz" width="100%"></p>

<p align="center"><a href="https://acuteflower.github.io/luz/de.html">Webseite</a> &nbsp;·&nbsp; <a href="https://acuteflower.github.io/luz/luzmenu.de.html">LuzMenu</a> &nbsp;·&nbsp; <a href="https://acuteflower.github.io/luz/luzhook.de.html">LuzHook</a> &nbsp;·&nbsp; <a href="https://github.com/acuteflower/luz/releases">Herunterladen</a> &nbsp;·&nbsp; <a href="README.md">English</a></p>

# Licht für deinen Storymodus.

Luz ist ein Mod-Manager, ein Trainer mit Fahr-HUD und der Hook, der beides ausführt, in einem Download. Alles öffnet sich im Spiel, in einem Look: F3 für deine Mods, F2 für deine Figur und deine Fahrt. *Luz* ist Spanisch für Licht.

> **1.0.0 · im Test** &nbsp; Der erste Release wird gerade im Spiel getestet. Rückmeldungen sind willkommen. Nur für den Offline-Storymodus. Nichts davon berührt das Online-Spiel.

## Ein Blick hinein

<table><tr><td width="20%" valign="top"><a href="docs/brand/de-mods.jpg"><img src="docs/brand/de-mods.jpg" alt="Luz · deine Mods"></a><br><sub><b>Luz · deine Mods</b><br>Jeden Mod mit F3 ein- und ausschalten, Favoriten oben, Tastenkonflikte markiert.</sub></td><td width="20%" valign="top"><a href="docs/brand/de-player.jpg"><img src="docs/brand/de-player.jpg" alt="LuzMenu · Spieler"></a><br><sub><b>LuzMenu · Spieler</b><br>Gesundheit, Ausdauer, Laufen, Springen, Fahndung: Regler mit dem Spielwert neben deinem.</sub></td><td width="20%" valign="top"><a href="docs/brand/de-hud.jpg"><img src="docs/brand/de-hud.jpg" alt="LuzMenu · HUD"></a><br><sub><b>LuzMenu · HUD</b><br>Tacho, Koordinaten, Bildrate, Fahndungs-Timer und angeheftete Werte, jede Anzeige einzeln.</sub></td><td width="20%" valign="top"><a href="docs/brand/de-safe.jpg"><img src="docs/brand/de-safe.jpg" alt="Sicherer Start"></a><br><sub><b>Sicherer Start</b><br>Nach einem Absturz zeigt Luz die letzten Änderungen und nimmt sie mit einer Taste zurück.</sub></td><td width="20%" valign="top"><a href="docs/brand/de-look.jpg"><img src="docs/brand/de-look.jpg" alt="Ein Look"></a><br><sub><b>Ein Look</b><br>Fünf Himmel, die der Spieluhr folgen; Glas, Unschärfe, Neon und Bewegung für beide Menüs.</sub></td></tr></table>

<sub>Vorschauen: die echten Menüs, mit ihrem eigenen Renderer über Screenshots aus dem Spiel gezeichnet.</sub>

<p align="center"><img src="docs/brand/live-hud.jpg" alt="HUD" width="100%"><br><sub>Echter Screenshot aus dem Spiel: Tacho und Bildrate des HUD während der Fahrt.</sub></p>

## Die Luz-Familie

| | | |
|---|---|---|
| **[Luz](https://acuteflower.github.io/luz/de.html)** · <kbd>F3</kbd><br>Mod-Manager | **[LuzMenu](https://acuteflower.github.io/luz/luzmenu.de.html)** · <kbd>F2</kbd><br>Trainer und HUD | **[LuzHook](https://acuteflower.github.io/luz/luzhook.de.html)** · <kbd>Insert</kbd><br>Laufzeit und SDK |
| *Deine Mods auf einen Tastendruck.*<br>• Jedes LuzHook-Plugin und jeden Layer-Mod ein- und ausschalten<br>• Favoriten, Profile (F7 wechselt), Tastenkonflikte<br>• Die Einstellungen jedes Mods aus seinem Manifest<br>• Sicherer Start nach einem Absturz, mit Rückgängig | *Stell deine Figur und deine Fahrt ein.*<br>• Gesundheit, Ausdauer, Heilung, Unverwundbarkeit<br>• Laufgeschwindigkeit, Sprunghöhe, Gleiten, Schwimmen<br>• Fahndung, Geld, wer dich ignoriert<br>• Ein HUD: Tacho, Koordinaten, FPS, Fahndungs-Timer, Angeheftetes | *Der Hook, der alles ausführt.*<br>• Findet das Spiel unter jedem Layer und bindet seine 6.800 Natives<br>• Lädt Plugins und lädt sie neu (Einfg)<br>• Absturzberichte und Spielstand-Sicherungen<br>• Ein C++-SDK, eine Native-Konsole und Spieltests |

## Herunterladen

Jeder [Release](https://github.com/acuteflower/luz/releases) enthält:

| | |
|---|---|
| `Luz-v1.0.0-windows-x64.zip` | Alles: LuzHook, Luz, LuzMenu, ihre Manifeste und `install.ps1`. **Nimm dieses.** |
| `LuzHook-v1.0.0-sdk.zip` | Zum Plugin-Schreiben: LuzHook.dll, die SDK-Header und Importbibliothek, ein Beispiel-Manifest. |
| `Luz.asi · LuzMenu.asi` | Ein Teil allein, um ihn in `mods\Luz` zu aktualisieren. Nur mit LuzHook derselben Version. |

## Installieren

1. **Du brauchst** · GTA VI für PC unter einem Layer (VIctory, darner, larp oder VODKA), im Storymodus. Sonst nichts, keinen anderen Script-Hook. ViceHook muss aus dem Mods-Ordner, das Installationsskript schiebt ihn beiseite.
2. **Herunterladen** · Die neueste `Luz-v1.0.0-windows-x64.zip` unter [Releases](https://github.com/acuteflower/luz/releases). Darin: `mods\` (LuzHook.dll und der Ordner Luz mit Luz und LuzMenu), das SDK und `install.ps1`.
3. **Installieren** · Spiel schließen. Zip entpacken, dann in diesem Ordner `powershell -ExecutionPolicy Bypass -File install.ps1 -Mods "<dein Layer>\mods"` ausführen (die Ordner stehen unten). Ohne `-Mods` sucht es die üblichen Ordner selbst. Was es ersetzt, landet in `mods\_before-luzhook-<Zeit>`.
4. **Spielen** · Spiel starten. Eine Willkommenskarte zeigt, dass Luz da ist: F3 für Luz, F2 für LuzMenu. `mods\Luz\LuzHook.log` sagt, was LuzHook gefunden hat, falls etwas fehlt.

| Layer | Mods-Ordner |
|---|---|
| VIctory and forks (foxhound …) | `%LOCALAPPDATA%\victory\mods` |
| darner | `%DARNER_HOME%\mods  or  %LOCALAPPDATA%\darner\mods` |
| larp | `<larp.exe folder>\mods  or  %LOCALAPPDATA%\larp\mods` |
| VODKA | `<vodka.exe folder>\mods  (or LARP_MODS_DIR)` |

```
mods\
  LuzHook.dll
  Luz\
    Luz.asi  LuzMenu.asi  *.luz.json  LuzHook.log
    settings\  crash\  saves\
```

## Tasten

| | |
|---|---|
| <kbd>F3</kbd> | Luz: Mod-Manager öffnen und schließen |
| <kbd>F2</kbd> | LuzMenu: Trainer öffnen und schließen |
| <kbd>F7</kbd> | Luz: nächstes Profil, von überall |
| <kbd>Einfg</kbd> | LuzHook: alle Plugins neu laden |
| <kbd>7 / 9</kbd> | Im Menü: Reiter davor / danach (Nummernblock) |
| <kbd>8 / 2</kbd> | Im Menü: hoch / runter |
| <kbd>4 / 6</kbd> | Markierten Wert ändern (gehalten: schneller) |
| <kbd>5</kbd> | Umschalten oder Livewert anheften |
| <kbd>Entf</kbd> | Zurück zum Wert des Spiels |
| <kbd>`</kbd> | Native-Konsole von LuzHook (nur im Dev-Modus) |

## LuzMenu

Trainer und HUD, F2. [Mehr auf seiner Seite](https://acuteflower.github.io/luz/luzmenu.de.html).

- **Zustand** · Gesundheit und ihr Maximum (50 bis 500 %), Selbstheilung (x0 bis x20), Ausdauer und wie schnell sie sinkt, alles auffüllen, sauber machen (Blut, Schmutz, Nässe).
- **Schutz** · Unverwundbar, Hinfallen an oder aus.
- **Bewegung** · Laufgeschwindigkeit x0,5 bis x5, Sprunghöhe x1 bis x10, Gleiten im Fall, Schwimmen x1 bis x5.
- **Fahndung** · Fahndungsstufe, die höchste mögliche, wie schnell du gesucht wirst, wer dich ignoriert, wie sichtbar du bist.
- **Geld** · Dein Bargeld, +250.000 $.
- **HUD** · Tacho (rund oder Ziffern, km/h oder mph, Strecke), Gesundheit und Ausdauer, Koordinaten und Richtung, Bildrate mit Verlauf, Fahndungs-Timer, angeheftete Werte. Alle sechs sind anfangs aus; Position und Größe bestimmst du.

## Sicher spielen

- **Sicherer Start** · Endete das Spiel mit einem Absturz, öffnet sich Luz von selbst und zeigt die Änderungen kurz davor. Eine Taste macht sie rückgängig.
- **Absturzberichte** · Ein Absturz hinterlässt `mods\Luz\crash\<Zeit>\report.txt`: wo es abstürzte, welches Plugin lief, seine letzten Natives, dazu ein Minidump. Luz zeigt ihn beim nächsten Start.
- **Spielstand-Sicherung** · Deine Spielstände (rund 1 MB) werden beim Start und vor Story-Sprüngen nach `mods\Luz\saves` kopiert, die letzten 20 bleiben. Einer kommt beim nächsten Start zurück, die ersetzten bleiben erhalten.
- **Nur offline** · LuzHook macht nichts online und sendet nichts. Kein Konto, keine Telemetrie, kein Updater.

## Für Modder

- **In Luz auftauchen** · Leg eine `<Plugin>.luz.json` neben dein Plugin: Name, Autor, Version, Tasten und Einstellungen. Luz listet es, markiert Tastenkonflikte und bearbeitet seine Einstellungen. [Beispiel](examples/NightCruise.luz.json) · [Schema](https://github.com/acuteflower/luz/blob/main/luz/manifests/luz.schema.json)
- **Ein Plugin schreiben** · Eine `.asi` in `mods\Luz` mit dem C++-SDK: aufgebaut wie Script Hook V, mit den Natives von GTA VI. [Plugin-Anleitung](https://github.com/acuteflower/luz/blob/main/docs/plugins.md) · [SDK-Header](https://github.com/acuteflower/luz/tree/main/sdk/inc)
- **Natives erforschen** · Der Dev-Modus bringt eine Konsole (jedes Native aufrufen), einen Aufruf-Tracer, Vorher-nachher-Vergleiche und Spieltests per Skript. [Dev-Modus](https://github.com/acuteflower/luz/blob/main/docs/dev-mode.md)

## Bauen

Windows x64, Visual Studio 2022 (Desktop C++), CMake 3.21+, Python 3:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
powershell -ExecutionPolicy Bypass -File tools\test.ps1
cmake --install build --prefix stage --config Release
```

`tools\test.ps1` führt alle Prüfungen aus, die kein Spiel brauchen. `tools\package.ps1` baut die Release-Downloads in `dist\`.

**Dokumentation:** [Plugins und SDK](docs/plugins.md) · [Dev-Modus](docs/dev-mode.md) · [Absturzberichte, Sicherungen](docs/safety.md) · [Layer](docs/layers.md) · [Luz und LuzMenu von innen](luz/README.md) · [Beispiele](examples/README.md) · [Änderungen](CHANGELOG.md)

## Fragen

<details><summary><b>Geht das online?</b></summary>

Nein, und das wird es nie. LuzHook bleibt im Offline-Storymodus.

</details>
<details><summary><b>Brauche ich ViceHook oder Script Hook?</b></summary>

Nein. LuzHook ersetzt ViceHook (es begann als dessen Fork). Beide laufen nicht zusammen; das Installationsskript schiebt ViceHook beiseite.

</details>
<details><summary><b>Welche Spielversion?</b></summary>

Xbox Series 1.0.2.1 (Build 1794606036) unter einem PC-Layer. Andere Builds: LuzHook bindet Natives über ihre ID und schreibt ins Log, was es gefunden hat.

</details>
<details><summary><b>Wo sind meine Einstellungen?</b></summary>

`mods\Luz\settings`: LuzHook.ini, Luz.ini, LuzMenu.ini, Profile. Ordner kopieren, um sie zu behalten.

</details>
<details><summary><b>Wie entferne ich es?</b></summary>

`mods\LuzHook.dll` und den Ordner `mods\Luz` löschen. Das Spiel selbst wird nie verändert.

</details>
<details><summary><b>Controller?</b></summary>

Ja: Xbox-Controller, und PlayStation-Controller, wo der Layer sie über SDL liest (VODKA, larp).

</details>
<details><summary><b>Etwas ist kaputt. Was schicke ich?</b></summary>

[Issue eröffnen](https://github.com/acuteflower/luz/issues/new/choose) mit den Schritten und `report.txt` aus `mods\Luz\crash`, falls vorhanden. Keine Spielstände, keine Spieldateien.

</details>

## Mitmachen

Beiträge sind willkommen: [Leitfaden](CONTRIBUTING.md) · [Fehler melden](https://github.com/acuteflower/luz/issues/new/choose).

## Credits

LuzHook begann als Fork von [ViceHook](https://github.com/0x000NULL/vicehook) von Ethan Aldrich (MIT). Native-Namen und -Typen aus der NativeDB von ScriptHook VI / modpapi (CC BY 4.0). MinHook von Tsuda Kageyu (BSD 2-Clause). Details: [NOTICE.md](NOTICE.md).

---

<sub>[MIT](LICENSE) · Unabhängiges Fanprojekt für den Offline-Storymodus. Keine Verbindung zu Rockstar Games oder Take-Two Interactive. Die Screenshots zeigen das Spiel; Menüs, Logo und Code gehören zum Projekt.</sub>
