# Luz · Kurzanleitung

## Dein HUD

Öffne **F2 → HUD**. Mit **Num 7 und 9** wechselst du den Reiter, mit **Num 8 und 2** die Zeile.
**Num 5** schaltet die Anzeige ein oder aus. **Num 4 und 6** ändern die Auswahl.
Schließe das Menü mit F2, um das HUD zu sehen. Ab Werk sind alle Anzeigen aus.

- **Tacho** zeigt die Geschwindigkeit aus deiner Positionsänderung. Der Wegzähler beginnt beim Ein- und Aussteigen neu.
  Bei „Nur im Fahrzeug“ verschwindet die Anzeige zu Fuß. Du kannst zwischen Rundtacho und kompakter Digitalanzeige
  sowie zwischen km/h und mph wechseln.
- **Gesundheit und Ausdauer** zeigt die Livewerte. Das Herz steht für Lebenspunkte, der Blitz für Ausdauer.
- **Koordinaten** zeigt X, Y, Z und deine Blickrichtung. Die Nadel dreht sich mit deiner Figur.
- **Bildrate** zeigt die FPS und bis zu zwölf Sekunden Verlauf aus dem Bildzähler des Spiels.
- **Fahndungs-Timer** zählt ab dem ersten beobachteten Stern. Nach der Flucht bleibt die Dauer sechs Sekunden sichtbar.
- **Angeheftete Werte** zeigt die Werte, die du im Reiter Spieler mit Num 5 fixiert hast.

Wähle Position und Größe unter Darstellung. Der rechte Rand gehört auch den Benachrichtigungen. Bei Platzmangel wird
der Tacho vorübergehend kompakt. Ein ruhiges Fahrprofil erhältst du mit Rundtacho, „Nur im Fahrzeug“ und Position unten.

## Dein Manager

**F3 → Mods** öffnet die Mod-Liste. Mit **Num 4** oder **Links** heftest du einen Favoriten an oder löst ihn wieder.
Ein Bild wie NightCruise.png neben NightCruise.asi ersetzt das Monogramm. Alternativ kannst du im Manifest das Feld
"logo" mit einem lokalen Bilddateinamen eintragen. Das Bild liegt dann neben dem Manifest.

**F3 → Luz → Erscheinungsbild** steuert beide Menüs. Die Automatik verwendet die Spielzeit, falls sie verfügbar ist.
Du kannst jedes der fünf Motive dauerhaft wählen. „Weniger Bewegung“ lässt kurze Überblendungen bestehen.
Transparenz startet bei 20 %, Hintergrundunschärfe bei 45 % und Neonstärke bei 65 %. Der Glasregler mischt den
Windows-Hintergrund bei. Bei 0 % oder fehlender Unterstützung bleibt die Fläche transparent.

**F3 → Verlauf** enthält die letzten 32 Ereignisse der aktuellen Sitzung. Identische Hinweise innerhalb von
3,2 Sekunden erscheinen zusammen. Hinweistöne sind standardmäßig aus. Der sichere Start hat Vorrang vor dem Startbanner.

## Dateien

Verwende LuzHook.dll, Luz.asi und LuzMenu.asi aus demselben Paket für den gemeinsamen Verlauf und das Startbanner.
Die Einstellungen liegen in mods/Luz/settings/Luz.ini und mods/Luz/settings/LuzMenu.ini.
