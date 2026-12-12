<p align="center"><img src="docs/brand/hero.png" alt="Luz" width="100%"></p>

<p align="center">[Luz](https://github.com/acuteflower/luz) · [LuzMenu](https://github.com/acuteflower/luzmenu) · **LuzHook** &nbsp;·&nbsp; <a href="https://acuteflower.github.io/luzhook/de.html">Webseite</a> &nbsp;·&nbsp; <a href="https://github.com/acuteflower/luz/releases">Herunterladen</a> &nbsp;·&nbsp; <a href="README.md">English</a></p>

# Der Hook unter der Luz-Familie.

LuzHook findet GTA VI unter jedem PC-Layer, bindet seine Natives und führt Plugins im Script-Thread des Spiels aus. Dieses Repository ist der Quellcode aller drei Teile: LuzHook, Luz und LuzMenu, mit SDK, Tests und Werkzeugen.

> **1.0.0 · im Test** &nbsp; Der erste Release wird gerade im Spiel getestet. Rückmeldungen sind willkommen. Nur für den Offline-Storymodus. Nichts davon berührt das Online-Spiel.

> Teil von [Luz](https://github.com/acuteflower/luz): dort gibt es das ganze Paket, LuzHook, Luz und LuzMenu in einem Download.

## Ein Blick hinein

<table><tr><td width="33%" valign="top"><a href="docs/brand/de-history.jpg"><img src="docs/brand/de-history.jpg" alt="Ein Verlauf"></a><br><sub><b>Ein Verlauf</b><br>LuzHook, Luz und LuzMenu teilen ihre Meldungen: die letzten 32 unter F3.</sub></td><td width="33%" valign="top"><a href="docs/brand/de-keys.jpg"><img src="docs/brand/de-keys.jpg" alt="Manifeste"></a><br><sub><b>Manifeste</b><br>Eine .luz.json neben einem Plugin nennt Luz seine Tasten und Einstellungen.</sub></td><td width="33%" valign="top"><a href="docs/brand/de-profiles.jpg"><img src="docs/brand/de-profiles.jpg" alt="Profile und Neuladen"></a><br><sub><b>Profile und Neuladen</b><br>Einfg lädt alle Plugins neu, ohne das Spiel neu zu starten.</sub></td></tr></table>

<sub>Vorschauen: die echten Menüs, mit ihrem eigenen Renderer über Screenshots aus dem Spiel gezeichnet.</sub>

<p align="center"><img src="docs/brand/live-hud.jpg" alt="HUD in game" width="100%"><br><sub>Echter Screenshot aus dem Spiel: Tacho und Bildrate des HUD während der Fahrt.</sub></p>

## Was LuzHook macht

- **Für Spieler** · Nichts zu tun: LuzHook kommt mit [Luz](https://github.com/acuteflower/luz), wird mit installiert und führt die Plugins aus. Einfg lädt sie neu, `mods\Luz\LuzHook.log` sagt, was es gefunden hat.
- **Unter der Haube** · Findet das Spiel über seinen Debug-Eintrag unter VIctory, darner, larp oder VODKA; bindet 6.829 Natives über ihre ID (Namen aus einer NativeDB, seit 1.0 207 mehr); führt Plugin-Skripte als Fibers im Script-Thread des Spiels aus; Tastatur und Controller; ein Overlay zum Zeichnen.
- **Sicherheit** · Absturzberichte mit dem laufenden Plugin und seinen letzten Natives; Spielstand-Sicherungen mit Rückgängig; ein Native, das dreimal hintereinander abstürzt, wird nicht mehr aufgerufen.
- **Dev-Modus** · `dev=1` in `settings\LuzHook.ini`: eine Konsole (Taste links neben der 1), die jedes Native aufruft, ein Aufruf-Tracer, `snap` / `diff` vorher und nachher, und Spieltests (`test`, `expect`, `press`) aus einer Datei.

## Bauen

Windows x64, Visual Studio 2022 (Desktop C++), CMake 3.21+, Python 3:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
powershell -ExecutionPolicy Bypass -File tools\test.ps1
cmake --install build --prefix stage --config Release
```

`tools\test.ps1` baut alles und führt die Selbsttests und die Renderer-Tests aus. Installieren in einen Layer: `install.ps1 -Mods "<layer>\mods"`.

## Dokumentation

[Plugins / SDK](docs/plugins.md) · [Dev mode](docs/dev-mode.md) · [Crash reports, saves](docs/safety.md) · [Layers](docs/layers.md) · [Luz and LuzMenu inside](luz/README.md) · [Native research](docs/forschungsagent.md) · [Changelog](CHANGELOG.md)

## Credits

LuzHook begann als Fork von [ViceHook](https://github.com/0x000NULL/vicehook) von Ethan Aldrich (MIT). Native-Namen und -Typen aus der NativeDB von ScriptHook VI / modpapi (CC BY 4.0). MinHook von Tsuda Kageyu (BSD 2-Clause). Details: [NOTICE.md](NOTICE.md).

## Mitmachen

Beiträge sind willkommen: [Leitfaden](CONTRIBUTING.md) · [Fehler melden](https://github.com/acuteflower/luzhook/issues/new/choose). Code gehört nach [LuzHook](https://github.com/acuteflower/luzhook), dort entstehen alle drei Teile.

---

<sub>[MIT](LICENSE) · [Hinweise zu Dritten](https://github.com/acuteflower/luzhook/blob/main/NOTICE.md) · Unabhängiges Fanprojekt für den Offline-Storymodus. Keine Verbindung zu Rockstar Games oder Take-Two Interactive. Die Screenshots zeigen das Spiel; Menüs, Logo und Code gehören zum Projekt.</sub>
