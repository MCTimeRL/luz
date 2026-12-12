# Arbeitsablauf

Vom Einfall bis zum Release, für jede Funktion gleich. Der Plan dahinter: [luzhook-konzept.md](luzhook-konzept.md).

## 1. Finden (Dev-Modus)

Dev-Modus an: in Luz LuzHook > Entwickler > Entwicklermodus (oder `dev=1` in `mods\Luz\settings\LuzHook.ini`), Spiel
neu starten. Die Werkzeuge beschreibt [dev-mode.md](dev-mode.md).

1. **Suchen:** In `sdk/inc/natives.h` nach Stichworten suchen (`PLAYER`, `WANTED`, `VEHICLE` ...). Jede Zeile hat
   Name, Parameter und die ID.
2. **Ausprobieren:** \` öffnet die Konsole. Native mit Argumenten eintippen, Ergebnis ansehen. `me`, `veh`, `here`
   stehen für dich, dein Fahrzeug, deine Position; `$1` ist das letzte Ergebnis.
3. **Abschauen:** Weiß man nicht, welches Native es ist: `trace count`, dann im Spiel die Handlung machen (Waffe
   kaufen, Auto tunen ...), danach steht in `mods\Luz\dev\LuzTrace.log`, welche Natives liefen. Mit `trace NAME` die
   Aufrufe eines Natives samt Argumenten mitschneiden.
4. **Wert suchen:** Kennt man einen Wert (Bargeld 1 250, ein Modell-Key), findet `trace find 1250` das Native, das
   ihn liest oder setzt.
5. **Wiederholbar machen:** Die Befehle in `mods\Luz\dev\LuzConsole.run` schreiben; sie laufen jedes Mal, wenn die
   Datei sich ändert.
6. **Aufschreiben:** `docs/research/<thema>.md`: was, wie gefunden, welcher Build, Status (vermutet / bestätigt).

Offline, ohne Spiel: `python -I tools/native_handler.py NAME` zeigt den Handler eines Natives disassembliert,
`--similar NAME` seine Geschwister (Natives, die dieselben Engine-Funktionen aufrufen). Damit arbeitet auch der
Forschungsagent ([forschungsagent.md](forschungsagent.md)); seine Funde liegen in `docs/research/agent/`.

Reicht kein Native: Engine-Funktion per Byte-Muster (`src/patterns.cpp`, geprüft in `tests/selftest.cpp` am Dump),
Versuche im Spiel mit SpawnLab (`build\Release\SpawnLab.asi` nach `mods\Luz`, Einfg).

## 2. Bauen

1. **Planen:** Für einen neuen LuzMenu-Tab zuerst die Zeilen im Konzept festlegen
   ([../luz/docs/luzmenu-konzept.md](../luz/docs/luzmenu-konzept.md)): was jede Zeile tut, ihre Beschreibung, ihre
   Vorschau, was beim Start wiederhergestellt wird.
2. **Logik testbar:** Was ohne Spiel geht (Stufen, Formate, Listen, Dateien), kommt in `player.h` / luzcore mit
   Prüfungen in `luz/tests/coretest.cpp`.
3. **Spielseite:** Natives nur im Skript-Fiber (`luz/src/menu/game.cpp`); die Karte legt Aufträge in die Warteschlange
   und liest die Momentaufnahme.
4. **Texte:** Englisch im Code, Deutsch in der Tabelle; Einstellungen in `settings\LuzMenu.ini` und im Manifest
   `luz/manifests/LuzMenu.luz.json`, damit Luz sie zeigt.

## 3. Prüfen

```
cmake --build build --config Release
powershell -ExecutionPolicy Bypass -File tools\test.ps1
```

Danach die Bilder in `%TEMP%\luz-shots` ansehen (jede Karte, jeder Zustand). Dann im Spiel:

```
powershell -ExecutionPolicy Bypass -File tools\install.ps1 -Mods "<VODKA>\target\release\mods"
```

Spiel starten, F2 / F3, die neue Funktion durchspielen, `mods\Luz\LuzHook.log` lesen. Während das Spiel läuft, lädt
Einfg die Plugins neu: Ein neu gebautes `LuzMenu.asi` nach `mods\Luz` kopieren, Einfg drücken, weiter testen.

## 4. Festhalten und veröffentlichen

1. Commit: eine Sache, verständliche Nachricht, keine Claude-Zeile.
2. `CHANGELOG.md`: was neu ist, und was davon im Spiel lief (wo, wann).
3. Release: Version in `src/core.cpp` (`kHookVersion`) und in den Manifesten, Tag `vX.Y.Z`, Zip aus
   `cmake --install build --prefix stage` (enthält `mods\`, `SDK\`, `install.ps1`).

## Upstream (ViceHook)

Ab und zu: `powershell -ExecutionPolicy Bypass -File tools\upstream.ps1`. Es zeigt die neuen ViceHook-Commits in den
Teilen, die wir übernommen haben. Lohnt einer (ein Fix im Kern, ein neues Engine-Muster, neue Forschung):

```
git cherry-pick -n <sha>
python -I tools\port_upstream.py
```

Bauen, `tools\test.ps1`, Diff ansehen (Pfade wie `mods\Luz` und Weggelassenes wie ViceMenu passt das Skript nicht an),
committen mit „Von ViceHook <sha>: ...“. Danach `tools\upstream.ps1 -Seen`.
