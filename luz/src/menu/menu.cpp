#include "menu/menu.h"
#include "menu/catalog.h"
#include "lists/landmarks.h"

#include <windows.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <map>

#include "core/keys.h"
#include "core/manifest.h"

namespace luz::menu {
namespace {

using namespace luz::ui;

constexpr const wchar_t* kVersion = L"1.0.0";

// LuzMenu's words in German. Anything not here stays English.
const std::map<std::wstring, std::wstring>& german() {
    static const std::map<std::wstring, std::wstring> t = {
        {L"Day part", L"Tageszeit"},
        {L"Jump to 06, 12, 18 or midnight.", L"Direkt zu 6, 12, 18 oder 0 Uhr springen."},
        {L"World", L"Welt"},
        {L"Body & clothing", L"Körper & Kleidung"},
        {L"Service & comfort", L"Service & Komfort"},
        {L"Vehicle care", L"Fahrzeugpflege"},
        {L"Lights & windows", L"Licht & Fenster"},
        {L"Atmosphere", L"Atmosphäre"},
        {L"Scenes", L"Szenen"},
        {L"Weather", L"Wetter"},
        {L"Time", L"Zeit"},
        {L"Street life", L"Straßenleben"},
        {L"Automatic", L"Automatisch"},
        {L"Sunny", L"Sonnig"},
        {L"Clear", L"Klar"},
        {L"High pressure", L"Hochdruck"},
        {L"Mixed clouds", L"Wechselhaft"},
        {L"Fog", L"Nebel"},
        {L"Dense fog", L"Dichter Nebel"},
        {L"Heavy rain", L"Starkregen"},
        {L"Thunderstorm", L"Gewitter"},
        {L"Lightning", L"Blitze"},
        {L"Tropical storm", L"Tropensturm"},
        {L"Hurricane", L"Hurrikan"},
        {L"Instant", L"Sofort"},
        {L"Unavailable in this build", L"In dieser Version nicht verfügbar"},
        {L"Choose time, weather and traffic together.", L"Uhrzeit, Wetter und Verkehr gemeinsam einstellen."},
        {L"Choose the sky or restore the natural cycle.", L"Wetter wählen oder den natürlichen Verlauf wiederherstellen."},
        {L"Individual care and stamina.", L"Ausdauer und einzelne Pflegeoptionen."},
        {L"Separate repairs, lights and windows.", L"Einzelne Reparaturen, Beleuchtung und Fenster."},
        {L"Refill stamina", L"Ausdauer auffüllen"},
        {L"Refill once without pinning.", L"Einmal auffüllen, ohne die Ausdauer zu fixieren."},
        {L"Clean outfit", L"Kleidung reinigen"},
        {L"Remove dirt from your clothes.", L"Schmutz von der Kleidung entfernen."},
        {L"Clear sweat", L"Schweiß entfernen"},
        {L"Remove sweat without changing your outfit.", L"Schweiß entfernen und die Kleidung so lassen."},
        {L"Dry off", L"Abtrocknen"},
        {L"Dry your character, clothes and hair.", L"Körper, Kleidung und Haare trocknen."},
        {L"Wet look", L"Nasse Kleidung & Haare"},
        {L"Soak your clothes and hair.", L"Kleidung und Haare durchnässen."},
        {L"Wash only", L"Nur waschen"},
        {L"Wash the vehicle without repairing damage.", L"Schmutz entfernen und Schäden beibehalten."},
        {L"Repair tyres", L"Reifen reparieren"},
        {L"Repair punctures only.", L"Nur die Reifen instand setzen."},
        {L"Repair engine", L"Motor reparieren"},
        {L"Restore engine health only.", L"Nur den Motor instand setzen."},
        {L"Hazard lights", L"Warnblinker"},
        {L"Switch both indicators together.", L"Beide Blinker gleichzeitig schalten."},
        {L"Cabin light", L"Innenlicht"},
        {L"Light up the interior.", L"Den Innenraum beleuchten."},
        {L"Lower windows", L"Fenster öffnen"},
        {L"Lower all windows.", L"Alle Fenster herunterfahren."},
        {L"Raise windows", L"Fenster schließen"},
        {L"Raise the front and rear side windows.", L"Vordere und hintere Seitenfenster schließen."},
        {L"Hold weather", L"Wetter halten"},
        {L"Freeze the current sky. Changes apply instantly while held.", L"Aktuelles Wetter halten. Wechsel erfolgen dann sofort."},
        {L"Transition", L"Übergang"},
        {L"Duration for the next weather change when unlocked.", L"Dauer des nächsten Wechsels bei freiem Wetter."},
        {L"Hour", L"Stunde"},
        {L"Jump one hour at a time, keeping the minutes.", L"Stundenweise springen und die Minuten beibehalten."},
        {L"Minute", L"Minute"},
        {L"Adjust the clock one minute at a time.", L"Die Uhr minutengenau einstellen."},
        {L"Pause clock", L"Uhr anhalten"},
        {L"Stop the clock while the world keeps moving.", L"Die Uhr anhalten. Die Spielwelt läuft weiter."},
        {L"Clock speed", L"Zeitverlauf"},
        {L"Change the length of a game minute.", L"Nur die Dauer einer Spielminute ändern."},
        {L"Traffic", L"Verkehr"},
        {L"Density of newly arriving vehicles.", L"Dichte neu auftauchender Fahrzeuge."},
        {L"Parked vehicles", L"Parkende Fahrzeuge"},
        {L"Density of newly parked vehicles.", L"Dichte neu erscheinender geparkter Fahrzeuge."},
        {L"Pedestrians", L"Fußgänger"},
        {L"Density of newly appearing pedestrians.", L"Dichte neu auftauchender Passanten."},
        {L"Restore world", L"Welt zurücksetzen"},
        {L"Release weather, clock and density controls. Keep the current time.", L"Wetter, Uhr und Dichte freigeben. Die aktuelle Uhrzeit bleibt."},
        {L"MENU", L"MENÜ"},
        {L"Player", L"Spieler"},
        {L"Settings", L"Einstellungen"},
        {L"Quick access", L"Schnellzugriff"},
        {L"Customization", L"Tuning & Optik"},
        {L"Handling", L"Fahrverhalten"},
        {L"Maintenance", L"Zustand & Pflege"},
        {L"Safety", L"Schutz & Sicherheit"},
        {L"Vehicle controls", L"Motor, Licht & Türen"},
        {L"Maneuvers", L"Fahrmanöver"},
        {L"Other actions", L"Weitere Aktionen"},
        {L"Condition", L"Zustand"},
        {L"Protection", L"Schutz"},
        {L"Movement", L"Bewegung"},
        {L"Being noticed", L"Auffallen"},
        {L"Money", L"Geld"},
        {L"General", L"Allgemein"},
        {L"Keys", L"Tasten"},
        {L"Health", L"Gesundheit"},
        {L"Stamina", L"Ausdauer"},
        {L"Live from the game. 5 pins it full: run, swim and climb without tiring.",
         L"Live aus dem Spiel. 5 heftet sie voll an: Rennen, Schwimmen und Klettern ohne Erschöpfung."},
        {L"Vitals", L"Vitalwerte"},
        {L"Shown while LuzMenu is closed", L"Gezeigt, wenn LuzMenu zu ist"},
        {L"Speedometer", L"Tacho"},
        {L"Health and stamina", L"Gesundheit und Ausdauer"},
        {L"Two live bars with the current values.", L"Zeigt beide Werte live mit farbigen Balken."},
        {L"Speedometer style", L"Tachostil"},
        {L"Choose a circular dial or a compact digital display.", L"Rundtacho oder kompakte Digitalanzeige."},
        {L"Dial", L"Rundtacho"}, {L"Compact", L"Kompakt"},
        {L"Only in vehicles", L"Nur im Fahrzeug"},
        {L"Hide the speedometer on foot.", L"Blendet den Tacho zu Fu\u00df aus."},
        {L"How fast you go, on foot and in a vehicle, measured from your position.",
         L"Wie schnell du bist, zu Fuß und im Fahrzeug, gemessen an deiner Position."},
        {L"Position", L"Koordinaten"},
        {L"Where you are: X, Y, height and the direction you face.", L"Wo du bist: X, Y, Höhe und deine Blickrichtung."},
        {L"Frame rate", L"Bildrate (FPS)"},
        {L"The game's frames a second, counted from its own frame counter.",
         L"Die Bilder pro Sekunde des Spiels, gezählt an seinem eigenen Bildzähler."},
        {L"Wanted timer", L"Fahndungs-Timer"},
        {L"While you are wanted: your stars and how long the chase has lasted; after it, how long it took.",
         L"Solange du gesucht wirst: deine Sterne und wie lange die Jagd schon dauert; danach, wie lange sie ging."},
        {L"Pinned values", L"Angeheftete Werte"},
        {L"What LuzMenu holds for you now: every pinned value with its number.",
         L"Was LuzMenu gerade für dich festhält: jeder angeheftete Wert mit seiner Zahl."},
        {L"Look", L"Darstellung"},
        {L"Speed unit", L"Tempo in"},
        {L"Kilometres or miles an hour.", L"Kilometer oder Meilen pro Stunde."},
        {L"Where", L"Position"},
        {L"Where on the right edge the HUD sits.", L"Wo am rechten Rand das HUD sitzt."},
        {L"Top", L"Oben"},
        {L"Middle", L"Mitte"},
        {L"Bottom", L"Unten"},
        {L"Size", L"Größe"},
        {L"How big the HUD is drawn.", L"Wie groß das HUD gezeichnet wird."},
        {L"Small", L"Klein"},
        {L"Normal", L"Normal"},
        {L"Large", L"Groß"},
        {L"WANTED", L"GESUCHT"},
        {L"ESCAPED", L"ENTKOMMEN"},
        {L"PINNED", L"ANGEHEFTET"},
        {L"not active", L"nicht aktiv"},
        {L"The game keeps no vitals for you now", L"Das Spiel führt gerade keine Vitalwerte für dich"},
        {L"The six values the game keeps for you besides your health, each live and each pinnable.",
         L"Die sechs Werte, die das Spiel neben der Gesundheit für dich führt, jeder live und jeder anheftbar."},
        {L"Vital 1", L"Wert 1"},
        {L"Vital 2", L"Wert 2"},
        {L"Vital 3", L"Wert 3"},
        {L"Vital 4", L"Wert 4"},
        {L"Vital 5", L"Wert 5"},
        {L"Vital 6", L"Wert 6"},
        {L"Fill up", L"Alles auffüllen"},
        {L"Your health, live from the game. 5 pins it: the game can't change it any more.",
         L"Deine Gesundheit, live aus dem Spiel. 5 heftet sie an: Das Spiel kann sie nicht mehr ändern."},
        {L"One of the six vitals, live from the game; which is which is still being found out.",
         L"Einer der sechs Vitalwerte, live aus dem Spiel; welcher was ist, wird noch erforscht."},
        {L"How fast you walk and run: half to five times the game's speed. 5 switches between the game's and yours, digits type it.",
         L"Wie schnell du gehst und rennst: halb bis fünfmal so schnell wie im Spiel. 5 wechselt zwischen Spiel und deinem Wert, Ziffern tippen ihn."},
        {L"Maximum health", L"Höchstgesundheit"},
        {L"How much health you can have, from half to five times the game's.",
         L"Wie viel Gesundheit du haben kannst, von halb bis fünfmal so viel wie im Spiel."},
        {L"Healing by itself", L"Selbstheilung"},
        {L"How fast health comes back on its own: x0 never, x1 as in the game, up to x20.",
         L"Wie schnell die Gesundheit von selbst zurückkommt: x0 nie, x1 wie im Spiel, bis x20."},
        {L"Stamina use", L"Ausdauer-Verbrauch"},
        {L"How fast running, swimming and climbing tire you: 0 % never, 100 % as in the game.",
         L"Wie schnell dich Rennen, Schwimmen und Klettern ermüden: 0 % nie, 100 % wie im Spiel."},
        {L"Clean up", L"Sauber machen"},
        {L"Blood, dirt and wetness off you.", L"Blut, Schmutz und Nässe weg."},
        {L"Cleaned up", L"Sauber"},
        {L"Gliding", L"Gleiten"},
        {L"Falls slow down: at 100 % you sink like a feather and land softly, from any height.",
         L"Stürze werden langsamer: bei 100 % sinkst du wie eine Feder und landest sanft, aus jeder Höhe."},
        {L"Swimming speed", L"Schwimmtempo"},
        {L"How fast you swim, on the water and under it: up to five times the game's speed.",
         L"Wie schnell du schwimmst, an der Oberfläche und darunter: bis fünfmal so schnell wie im Spiel."},
        {L"How fast you are wanted", L"Wie schnell gesucht"},
        {L"How quickly the police notice what you do: 0 % hardly at all, 100 % as in the game.",
         L"Wie schnell die Polizei bemerkt, was du tust: 0 % kaum, 100 % wie im Spiel."},
        {L"How high you jump: x1 is the game's own jump, x10 about ten times as high.",
         L"Wie hoch du springst: x1 ist der Sprung des Spiels, x10 etwa zehnmal so hoch."},
        {L"Live from the game. 5 pins it: at no star you are never wanted, at three the chase never ends.",
         L"Live aus dem Spiel. 5 heftet sie an: bei keinem Stern wirst du nie gesucht, bei drei endet die Jagd nie."},
        {L"The most stars the police can give you; five is the game's own.",
         L"Die meisten Sterne, die dir die Polizei geben kann; fünf ist der Wert des Spiels."},
        {L"Who doesn't react to you: the police, even while you are wanted, or everyone.",
         L"Wer nicht auf dich reagiert: die Polizei, auch wenn du gesucht wirst, oder alle."},
        {L"Health, stamina and the six vitals full. The preview shows your health now and after.",
         L"Gesundheit, Ausdauer und die sechs Vitalwerte voll. Die Vorschau zeigt die Gesundheit jetzt und danach."},
        {L"Invincible", L"Unverwundbar"},
        {L"No damage from bullets, falls, explosions or fire. Off: you can be hurt again.",
         L"Kein Schaden durch Schüsse, Stürze, Explosionen oder Feuer. Aus: wieder normal verwundbar."},
        {L"Falling over", L"Umfallen"},
        {L"Whether hits and shoves knock you over.", L"Ob Treffer und Stöße dich umwerfen."},
        {L"As in the game", L"Wie im Spiel"},
        {L"Never", L"Nie"},
        {L"Running speed", L"Lauftempo"},
        {L"Jump height", L"Sprunghöhe"},
        {L"With Invincible off, a high landing can hurt", L"Ohne Unverwundbar kann eine hohe Landung wehtun"},
        {L"Wanted level", L"Fahndung"},
        {L"Highest wanted level", L"Höchste Fahndung"},
        {L"Who ignores you", L"Wer dich ignoriert"},
        {L"Nobody", L"Niemand"},
        {L"The police", L"Die Polizei"},
        {L"Everyone", L"Alle"},
        {L"Visibility", L"Sichtbarkeit"},
        {L"How much of you is seen: 100 % as in the game, 0 % invisible, see-through in between.",
         L"Wie viel von dir zu sehen ist: 100 % wie im Spiel, 0 % unsichtbar, dazwischen durchscheinend."},
        {L"Cash", L"Bargeld"},
        {L"What you carry now.", L"Was du gerade bei dir hast."},
        {L"+$250,000", L"+250.000 $"},
        {L"The game's own cash cheat. The preview shows your cash now and after.",
         L"Der Geld-Cheat des Spiels. Die Vorschau zeigt dein Bargeld jetzt und danach."},
        {L"Counts in your story save", L"Zählt in deinem Story-Spielstand"},
        {L"Reset this tab", L"Diesen Tab zurücksetzen"},
        {L"Everything on this tab back to the game's own values, and nothing pinned.",
         L"Alles in diesem Tab zurück auf die Werte des Spiels, nichts mehr angeheftet."},
        {L"Language", L"Sprache"},
        {L"The language of LuzMenu. Automatic follows Windows.", L"Die Sprache von LuzMenu. Automatisch folgt Windows."},
        {L"Automatic", L"Automatisch"},
        {L"Restore at start", L"Beim Start wiederherstellen"},
        {L"Values you changed and values you pinned are set again at the next start.",
         L"Geänderte und angeheftete Werte gelten beim nächsten Start wieder."},
        {L"Open LuzMenu", L"LuzMenu öffnen"},
        {L"Opens and closes LuzMenu. Luz warns when another mod uses the same key.",
         L"Öffnet und schließt LuzMenu. Luz warnt, wenn eine andere Mod dieselbe Taste nutzt."},
        {L"On", L"An"},
        {L"Off", L"Aus"},
        {L"Game", L"Spiel"},
        {L"NONE", L"KEINE"},
        {L"PRESS A KEY", L"TASTE DRÜCKEN"},
        {L"Press the key to use. Esc keeps the one it has.", L"Drück die neue Taste. Esc behält die alte."},
        {L"Type the value, 5 or Enter takes it, Esc drops it.", L"Wert eingeben. 5 oder Enter bestätigt, Esc bricht ab."},
        {L"Not a number", L"Keine Zahl"},
        {L"Action", L"Aktion"},
        {L"Live from the game", L"Live aus dem Spiel"},
        {L"Pinned: the game can't change it", L"Angeheftet: Das Spiel kann den Wert nicht ändern"},
        {L"Pinned", L"Angeheftet"},
        {L"Unpinned", L"Gelöst"},
        {L"Only pinning works here: 5", L"Hier kannst du den Wert nur mit 5 anheften."},
        {L"The game gives no stamina to read; 5 still pins it full",
         L"Ausdauer unbekannt. Mit 5 auf 100 % anheften."},
        {L"The game gives no value to read here", L"Der Wert ist gerade nicht verfügbar."},
        {L"Waits until you are in the game", L"Wartet, bis du im Spiel bist"},
        {L"This LuzHook gives LuzMenu no natives", L"LuzHook stellt keine Natives bereit."},
        {L"NO NATIVES", L"KEINE NATIVES"},
        {L"WAITING FOR THE GAME", L"WARTET AUF DAS SPIEL"},
        {L"Healed", L"Geheilt"},
        {L"Cash added", L"Bargeld hinzugefügt"},
        {L"The cash cheat ran, the cash did not change", L"Der Geld-Cheat lief, das Bargeld blieb gleich"},
        {L"The cash cheat did not run (LuzHook.log says why)", L"Der Geld-Cheat lief nicht (LuzHook.log sagt warum)"},
        {L"This LuzHook has no cash cheat", L"Dieser LuzHook hat keinen Geld-Cheat"},
        {L"The other character is not available", L"Der andere Charakter ist nicht da"},
        {L"Brought the other character", L"Anderen Charakter hergeholt"},
        {L"Everything on this tab is back to the game's", L"Alles in diesem Tab ist wieder wie im Spiel"},
        {L"Applied", L"Übernommen"},
        {L"Could not write LuzMenu.ini", L"LuzMenu.ini ließ sich nicht schreiben"},
        {L"SWITCH", L"SCHALTEN"},
        {L"CHANGE", L"ÄNDERN"},
        {L"GAME", L"SPIEL"},
        {L"PIN", L"ANHEFTEN"},
        {L"UNPIN", L"LÖSEN"},
        {L"TAKE", L"ÜBERNEHMEN"},
        {L"DROP", L"VERWERFEN"},
        {L"OPEN", L"ÖFFNEN"},
        {L"BACK", L"ZURÜCK"},
        {L"DO", L"AUSFÜHREN"},
        {L"CLOSE", L"SCHLIESSEN"},
        {L"KEEP", L"BEHALTEN"},
        {L"TABS", L"TABS"},
        // Money, exact.
        {L"Your cash, live from the game. Type an amount to set it to the dollar; 5 pins it: it stays that amount.",
         L"Dein Bargeld, live aus dem Spiel. Tipp einen Betrag, dann gilt er auf den Dollar genau; 5 heftet ihn an: Er bleibt so."},
        {L"Cash set", L"Bargeld gesetzt"},
        {L"Cash could not be set (LuzHook.log says why)", L"Bargeld ließ sich nicht setzen (LuzHook.log sagt warum)"},
        {L"This LuzHook can't set cash", L"Dieser LuzHook kann kein Bargeld setzen"},
        {L"The first time LuzHook looks for your cash in the game's memory: a few seconds",
         L"Beim ersten Mal sucht LuzHook dein Bargeld im Speicher des Spiels: ein paar Sekunden"},
        // The vehicle tab.
        {L"Vehicle", L"Fahrzeug"},
        {L"Body", L"Karosserie"},
        {L"Engine", L"Motor"},
        {L"The body's health, live. Type a value to set it; 5 pins it: dents and scrapes don't stay.",
         L"Zustand der Karosserie, live. Wert tippen setzt ihn; 5 heftet ihn an: Beulen und Kratzer bleiben nicht."},
        {L"The engine's health, live. 5 pins it: it never smokes, stalls or burns.",
         L"Zustand des Motors, live. 5 heftet ihn an: Er raucht, stirbt und brennt nie."},
        {L"Repair and wash", L"Reparieren und waschen"},
        {L"Body, engine, tank and tyres as new, and clean.", L"Karosserie, Motor, Tank und Reifen wie neu, dazu sauber."},
        {L"Indestructible", L"Unzerstörbar"},
        {L"No damage, no dents, tyres that don't burst, no fire in the tank.",
         L"Kein Schaden, keine Beulen, Reifen platzen nicht, kein Feuer im Tank."},
        {L"Auto repair", L"Automatische Reparatur"},
        {L"Any damage is gone again within half a second.", L"Jeder Schaden ist nach einer halben Sekunde wieder weg."},
        {L"Always clean", L"Immer sauber"},
        {L"Dirt and mud never stay on it.", L"Schmutz und Schlamm bleiben nie haften."},
        {L"Seatbelt", L"Angeschnallt"},
        {L"You are never thrown off a bike or through the windscreen.",
         L"Du fliegst nie vom Motorrad oder durch die Windschutzscheibe."},
        {L"Driving", L"Fahren"},
        {L"Engine power", L"Motorleistung"},
        {L"How hard it pulls: x1 as the game made it, up to x10.", L"Wie stark er zieht: x1 wie im Spiel, bis x10."},
        {L"Top speed", L"Höchstgeschwindigkeit"},
        {L"How fast it can go at most: 100 % as made, up to three times that.",
         L"Wie schnell er höchstens fährt: 100 % wie gebaut, bis dreimal so schnell."},
        {L"Grip", L"Haftung"},
        {L"How much the tyres hold the road: less slides and drifts, more sticks in every corner.",
         L"Wie fest die Reifen greifen: weniger rutscht und driftet, mehr klebt in jeder Kurve."},
        {L"Cruise control", L"Tempomat"},
        {L"Your speed, live. Type one to be at it at once; 5 pins the speed: it is held on the road until you brake (S or Space).",
         L"Dein Tempo, live. Tipp eins, dann bist du sofort so schnell; 5 heftet es an: Es wird gehalten, bis du bremst (S oder Leertaste)."},
        {L"Nitro (Shift)", L"Nitro (Umschalt)"},
        {L"Hold Shift while you drive for a push forward, up to about 400 km/h.",
         L"Halte Umschalt beim Fahren für einen Schub nach vorn, bis etwa 400 km/h."},
        {L"Gravity in the air", L"Schwerkraft in der Luft"},
        {L"How hard jumps pull you back down: 100 % as in the game, 0 % you float on.",
         L"Wie stark dich Sprünge zurückziehen: 100 % wie im Spiel, bei 0 % schwebst du weiter."},
        {L"Lights", L"Licht"},
        {L"Headlights as the game switches them, always on, or off.", L"Scheinwerfer wie im Spiel, immer an oder aus."},
        {L"Always on", L"Immer an"},
        {L"Locked", L"Abgeschlossen"},
        {L"Nobody else gets in.", L"Niemand sonst steigt ein."},
        {L"Engine keeps running", L"Motor läuft weiter"},
        {L"When you get out, the engine stays on.", L"Wenn du aussteigst, bleibt der Motor an."},
        {L"How much of the vehicle is seen: 100 % as in the game, 0 % invisible.",
         L"Wie viel vom Fahrzeug zu sehen ist: 100 % wie im Spiel, 0 % unsichtbar."},
        {L"Right now", L"Sofort"},
        {L"Flip upright", L"Fahrzeug aufrichten"},
        {L"On its wheels again, facing the same way.", L"Wieder auf den Rädern, in dieselbe Richtung."},
        {L"Boost", L"Schub"},
        {L"About 55 km/h more, at once.", L"Sofort etwa 55 km/h mehr."},
        {L"Jump", L"Springen"},
        {L"Up into the air, keeping your speed.", L"Hoch in die Luft, mit deinem Tempo."},
        {L"Stop", L"Sofort anhalten"},
        {L"Standing still at once.", L"Sofort stehen."},
        {L"Toggle engine", L"Motor an/aus"},
        {L"Switches the engine off, and on again.", L"Schaltet den Motor aus und wieder an."},
        {L"Doors open and shut", L"Türen öffnen/schließen"},
        {L"Opens every door, hood and trunk; again shuts them.", L"Öffnet alle Türen, Haube und Kofferraum; noch mal schließt sie."},
        {L"Into the nearest vehicle", L"Ins nächste Fahrzeug"},
        {L"The nearest vehicle within 50 m, you at the wheel.", L"Das nächste Fahrzeug im Umkreis von 50 m, du am Steuer."},
        {L"Explode", L"Explodieren"},
        {L"Blows the vehicle up.", L"Sprengt das Fahrzeug."},
        {L"Hurts you unless you are Invincible", L"Verletzt dich, außer du bist unverwundbar"},
        {L"Paint & styling", L"Lack & Styling"},
        {L"Paint, window tint, neon, wheels and rims, put on the vehicle you are in.",
         L"Lack, Scheibentönung, Neon, Räder und Felgen, direkt am Fahrzeug, in dem du sitzt."},
        {L"Performance parts", L"Tuningteile"},
        {L"Engine, transmission, brakes and suspension parts from the game's catalogue.",
         L"Motor-, Getriebe-, Bremsen- und Fahrwerksteile aus dem Katalog des Spiels."},
        {L"Parts by number: what each one does is still being found out.",
         L"Teile nach Nummer: Was jedes tut, wird noch erforscht."},
        {L"Spawn a vehicle", L"Fahrzeug spawnen"},
        {L"Any of the game's vehicles, 5 m in front of you.", L"Jedes Fahrzeug des Spiels, 5 m vor dir."},
        {L"Category", L"Kategorie"},
        {L"More", L"Mehr anzeigen"},
        {L"Show the next models in this category.", L"Weitere Modelle dieser Kategorie anzeigen."},
        {L"Spawn this vehicle immediately.", L"Dieses Fahrzeug sofort spawnen."},
        {L"SPAWN", L"SPAWNEN"},
        {L"Pistols", L"Pistolen"}, {L"Revolvers", L"Revolver"}, {L"SMGs", L"Maschinenpistolen"},
        {L"Shotguns", L"Schrotflinten"}, {L"Assault rifles", L"Sturmgewehre"}, {L"Tactical rifles", L"Taktische Gewehre"},
        {L"Sniper rifles", L"Präzisionsgewehre"}, {L"Machine guns", L"Maschinengewehre"}, {L"Launchers", L"Werfer"},
        {L"Thrown", L"Wurfobjekte"}, {L"Special", L"Spezial"}, {L"Melee", L"Nahkampf"}, {L"Tools", L"Werkzeuge"},
        {L"Sports", L"Sport"}, {L"Other", L"Sonstiges"},
        {L"Weapons", L"Waffen"},
        {L"Owned", L"Im Besitz"},
        {L"Favorites", L"Favoriten"},
        {L"View", L"Ansicht"},
        {L"FAVORITE", L"FAVORIT"},
        {L"Inventory", L"Inventar"},
        {L"Map waypoint", L"Zum Wegpunkt"}, {L"Previous location", L"Zurück zum letzten Ort"},
        {L"Saved places", L"Meine Orte"}, {L"Mission locations", L"Missionsorte"},
        {L"Save position", L"Position speichern"}, {L"Save here with 5.", L"Mit 5 die aktuelle Position speichern."},
        {L"Location saved", L"Ort gespeichert"}, {L"Location cleared", L"Ort entfernt"},
        {L"Travel unavailable", L"Teleport nicht verfügbar"}, {L"Set a waypoint first", L"Zuerst einen Wegpunkt setzen"},
        {L"No destination", L"Noch kein Ziel vorhanden"}, {L"Arrived", L"Ziel erreicht"},
        {L"Travel canceled", L"Teleport abgebrochen · Zurück am Start"},
        {L"Travel with your current vehicle.", L"Dein aktuelles Fahrzeug kommt mit."},
        {L"Return to where the last trip started.", L"Zum Ausgangspunkt des letzten Teleports zurückkehren."},
        {L"Travel to the marked location.", L"Zum markierten Ort auf der Karte reisen."},
        {L"Browse mission start locations.", L"Startorte nach Missionsnamen durchsuchen."},
        {L"TRAVEL", L"REISEN"}, {L"SAVE", L"SPEICHERN"}, {L"CLEAR", L"LÖSCHEN"},
        {L"Press 5 for all views or use 4 and 6.", L"Mit 5 die Übersicht öffnen oder mit 4 und 6 wechseln."},
        {L"Add or remove a favorite.", L"Favorit hinzufügen oder entfernen."},
        {L"LIST", L"LISTE"},
        {L"SELECT", L"AUSWÄHLEN"},
        {L"Select to apply. Back keeps your previous choice.", L"Auswahl bestätigen oder mit Zurück die bisherige Auswahl behalten."},
        {L"Open the list with 5 or browse categories with 4 and 6.", L"Mit 5 die Liste öffnen oder mit 4 und 6 die Kategorie wechseln."},
        {L"Model", L"Modell"},
        {L"Open the model list with 5. Type a number to jump directly to a model.", L"Mit 5 die Modellliste öffnen oder direkt die Modellnummer eingeben."},
        {L"Enter after spawning", L"Direkt einsteigen"},
        {L"You sit at its wheel as soon as it stands there.", L"Du sitzt am Steuer, sobald es dasteht."},
        {L"Spawn", L"Spawnen"},
        {L"Spawns the model chosen above.", L"Spawnt das oben gewählte Modell."},
        {L"Paint 1", L"Lack 1"}, {L"Paint 2", L"Lack 2"}, {L"Paint 3", L"Lack 3"}, {L"Paint 4", L"Lack 4"}, {L"Paint 5", L"Lack 5"},
        {L"Window tint", L"Scheibentönung"}, {L"Neon", L"Neon"}, {L"Wheels", L"Räder"}, {L"Rims", L"Felgen"},
        {L"Transmission", L"Getriebe"}, {L"Brakes", L"Bremsen"}, {L"Suspension", L"Fahrwerk"},
        {L"One of the game's options for this slot, put on at once. The game can't read it back: what shows is the last one set here.",
         L"Eine der Möglichkeiten des Spiels für diesen Platz, sofort angebracht. Das Spiel kann sie nicht auslesen: Gezeigt wird die zuletzt hier gesetzte."},
        {L"Get in a vehicle first", L"Steig erst in ein Fahrzeug"},
        {L"Acts on the vehicle you are in", L"Wirkt auf das Fahrzeug, in dem du sitzt"},
        {L"Vehicle repaired", L"Fahrzeug repariert"},
        {L"Engine on", L"Motor an"},
        {L"Engine off", L"Motor aus"},
        {L"No vehicle within 50 m", L"Kein Fahrzeug im Umkreis von 50 m"},
        {L"In the nearest vehicle", L"Im nächsten Fahrzeug"},
        {L"Vehicle spawned", L"Fahrzeug gespawnt"},
        {L"The vehicle did not spawn (LuzHook.log says why)", L"Das Fahrzeug kam nicht (LuzHook.log sagt warum)"},
        {L"This LuzHook can't spawn vehicles", L"Dieser LuzHook kann keine Fahrzeuge spawnen"},
        {L"ON FOOT", L"ZU FUSS"},
    };
    return t;
}

const char* kLangValues[] = {"auto", "en", "de"};

// What 5 switches a slider to from the game's value, before it has had one of its own.
constexpr int kFirstOwn[kFeatureCount] = {1, 1, 1, 0, 200, 50, 2, 200, 50, 0, 60, 20, 50,
                                          1, 1, 1, 1, 30, 150, 150, 30, 1, 1, 1, 50, 1};

// How long a value set from the card is shown before the game's own is again.
constexpr double kEditShown = 1.5;

}  // namespace

// ---- Start ------------------------------------------------------------------------------------------------------

MenuScreen::MenuScreen(std::wstring dir, std::wstring hostName, std::wstring hostVersion, Shared* shared)
    : dir_(std::move(dir)), hostName_(std::move(hostName)), hostVersion_(std::move(hostVersion)), shared_(shared) {
    CreateDirectoryW((dir_ + L"\\settings").c_str(), nullptr);
    ini_ = dir_ + L"\\settings\\LuzMenu.ini";
    for (double& a : editedAt_) a = -10;
    for (int& v : lookSel_) v = -1;
    for (int& v : partSel_) v = -1;
    buildTabs();
    loadIni(true);
    noteOwnWrite();
    snap_ = shared_->snapshot();
}

void MenuScreen::buildTabs() {
    auto header = [](const wchar_t* label) {
        Row r;
        r.kind = Kind::Header;
        r.label = label;
        return r;
    };
    auto row = [](Kind k, const wchar_t* label, const wchar_t* help, const wchar_t* note = L"") {
        Row r;
        r.kind = k;
        r.label = label;
        r.help = help;
        r.note = note;
        return r;
    };
    auto feature = [&](Kind k, int f, const wchar_t* label, const wchar_t* help, const wchar_t* note = L"") {
        Row r = row(k, label, help, note);
        r.feature = f;
        return r;
    };
    auto live = [&](Kind k, int l, const wchar_t* label, const wchar_t* help) {
        Row r = row(k, label, help);
        r.live = l;
        return r;
    };
    auto action = [&](Act a, const wchar_t* label, const wchar_t* help, const wchar_t* note = L"") {
        Row r = row(Kind::Action, label, help, note);
        r.act = a;
        return r;
    };

    auto page = [&](int which, const wchar_t* label, const wchar_t* help, const wchar_t* note = L"") {
        Row r = row(Kind::Page, label, help, note);
        r.page = which;
        return r;
    };

    // The vitals' page.
    Tab vitals{L"Vitals", Icon::Health, {}};
    {
        static const wchar_t* names[6] = {L"Vital 1", L"Vital 2", L"Vital 3", L"Vital 4", L"Vital 5", L"Vital 6"};
        for (int i = 0; i < 6; i++)
            vitals.rows.push_back(live(Kind::Live, kVital0 + i, names[i],
                                       L"One of the six vitals, live from the game; which is which is still being found out."));
    }
    pages_ = {vitals};

    Tab player{L"Player", Icon::Player, {}};
    auto& p = player.rows;
    p.push_back(header(L"Condition"));
    p.push_back(live(Kind::Live, kHealth, L"Health",
                     L"Your health, live from the game. 5 pins it: the game can't change it any more."));
    p.push_back(feature(Kind::Slider, kMaxHealth, L"Maximum health",
                        L"How much health you can have, from half to five times the game's."));
    p.push_back(feature(Kind::Slider, kRegen, L"Healing by itself",
                        L"How fast health comes back on its own: x0 never, x1 as in the game, up to x20."));
    {
        Row r = live(Kind::Live, kStamina, L"Stamina",
                     L"Live from the game. 5 pins it full: run, swim and climb without tiring.");
        r.settable = false;
        p.push_back(r);
    }
    p.push_back(feature(Kind::Slider, kStaminaUse, L"Stamina use",
                        L"How fast running, swimming and climbing tire you: 0 % never, 100 % as in the game."));
    {
        Row r = row(Kind::Page, L"Vitals",
                    L"The six values the game keeps for you besides your health, each live and each pinnable.");
        r.page = 0;
        p.push_back(r);
    }
    p.push_back(action(Act::Heal, L"Fill up", L"Health, stamina and the six vitals full. The preview shows your health now and after."));
    p.push_back(action(Act::Clean, L"Clean up", L"Blood, dirt and wetness off you."));
    p.push_back(page(5,L"Body & clothing",L"Individual care and stamina."));
    p.push_back(header(L"Protection"));
    p.push_back(feature(Kind::Toggle, kGod, L"Invincible",
                        L"No damage from bullets, falls, explosions or fire. Off: you can be hurt again."));
    {
        Row r = feature(Kind::Choice, kRagdoll, L"Falling over", L"Whether hits and shoves knock you over.");
        r.options = {L"As in the game", L"Never"};
        p.push_back(r);
    }
    p.push_back(feature(Kind::Slider, kGlide, L"Gliding",
                        L"Falls slow down: at 100 % you sink like a feather and land softly, from any height."));
    p.push_back(header(L"Movement"));
    p.push_back(feature(Kind::Slider, kRunRate, L"Running speed",
                        L"How fast you walk and run: half to five times the game's speed. 5 switches between the game's and yours, digits type it."));
    p.push_back(feature(Kind::Slider, kSwim, L"Swimming speed",
                        L"How fast you swim, on the water and under it: up to five times the game's speed."));
    p.push_back(feature(Kind::Slider, kJump, L"Jump height",
                        L"How high you jump: x1 is the game's own jump, x10 about ten times as high.",
                        L"With Invincible off, a high landing can hurt"));
    p.push_back(header(L"Being noticed"));
    p.push_back(live(Kind::Stars, kWanted, L"Wanted level",
                     L"Live from the game. 5 pins it: at no star you are never wanted, at three the chase never ends."));
    p.push_back(feature(Kind::Stars, kMaxWanted, L"Highest wanted level",
                        L"The most stars the police can give you; five is the game's own."));
    p.push_back(feature(Kind::Slider, kWantedRate, L"How fast you are wanted",
                        L"How quickly the police notice what you do: 0 % hardly at all, 100 % as in the game."));
    {
        Row r = feature(Kind::Choice, kIgnore, L"Who ignores you",
                        L"Who doesn't react to you: the police, even while you are wanted, or everyone.");
        r.options = {L"Nobody", L"The police", L"Everyone"};
        p.push_back(r);
    }
    p.push_back(feature(Kind::Slider, kVisibility, L"Visibility",
                        L"How much of you is seen: 100 % as in the game, 0 % invisible, see-through in between."));
    p.push_back(header(L"Money"));
    p.push_back(live(Kind::Live, kCash, L"Cash",
                     L"Your cash, live from the game. Type an amount to set it to the dollar; 5 pins it: it stays that amount."));
    p.push_back(action(Act::AddCash, L"+$250,000", L"The game's own cash cheat. The preview shows your cash now and after.",
                       L"Counts in your story save"));
    {
        Row r = row(Kind::Reset, L"Reset this tab", L"Everything on this tab back to the game's own values, and nothing pinned.");
        r.setting = "reset.player";
        p.push_back(r);
    }

    // The vehicle's pages: looks, parts, spawning.
    auto pick = [&](Pick what, int slot, const wchar_t* label, const wchar_t* help) {
        Row r = row(Kind::Pick, label, help);
        r.pick = what;
        r.slot = slot;
        return r;
    };
    static const wchar_t* lookNames[] = {L"Paint 1", L"Paint 2", L"Paint 3", L"Paint 4", L"Paint 5",
                                         L"Window tint", L"Neon", L"Wheels", L"Rims"};
    static const wchar_t* partNames[] = {L"Engine", L"Transmission", L"Brakes", L"Suspension"};
    constexpr const wchar_t* kSlotHelp = L"One of the game's options for this slot, put on at once. The game can't read it back: what shows is the last one set here.";
    Tab looks{L"Paint & styling", Icon::Car, {}};
    for (int i = 0; i < kLookSlots; i++)
        looks.rows.push_back(pick(Pick::Look, i, i < 9 ? lookNames[i] : L"", kSlotHelp));
    looks.rows.push_back(feature(Kind::Slider, kVehVisible, L"Visibility",
                                 L"How much of the vehicle is seen: 100 % as in the game, 0 % invisible."));
    Tab parts{L"Performance parts", Icon::Car, {}};
    for (int i = 0; i < kPartSlots; i++) parts.rows.push_back(pick(Pick::Part, i, i < 4 ? partNames[i] : L"", kSlotHelp));
    Tab spawn{L"Spawn a vehicle", Icon::Car, {}};
    {
        Row r = row(Kind::Toggle, L"Enter after spawning", L"You sit at its wheel as soon as it stands there.");
        r.setting = "spawn.getIn";
        spawn.rows.push_back(r);
    }
    spawn.rows.push_back(pick(Pick::Group, -1, L"Category", L"Open the list with 5 or browse categories with 4 and 6."));
    pages_.push_back(looks);   // 1
    pages_.push_back(parts);   // 2
    pages_.push_back(spawn);   // 3
    pages_.push_back({L"", Icon::Car, {}});  // 4: category browser
    showModels();
    auto control = [&](Command cmd,const wchar_t* name,const wchar_t* help,int value=0) {
        Row r = row(Kind::Control,name,help);
        r.slot = cmd;
        r.page = value;
        return r;
    };
    Tab body{L"Body & clothing",Icon::Player,{}}, service{L"Service & comfort",Icon::Car,{}};
    Tab world{L"World",Icon::World,{}}, scenesTab{L"Scenes",Icon::World,{}}, weatherTab{L"Weather",Icon::Weather,{}};
    world.rows.push_back(header(L"Atmosphere"));
    world.rows.push_back(page(7,L"Scenes",L"Choose time, weather and traffic together."));
    world.rows.push_back(page(8,L"Weather",L"Choose the sky or restore the natural cycle."));
    body.rows.push_back(control(Refill,L"Refill stamina",L"Refill once without pinning."));
    body.rows.push_back(control(Laundry,L"Clean outfit",L"Remove dirt from your clothes."));
    body.rows.push_back(control(Sweat,L"Clear sweat",L"Remove sweat without changing your outfit."));
    body.rows.push_back(control(Dry,L"Dry off",L"Dry your character, clothes and hair."));
    body.rows.push_back(control(Soak,L"Wet look",L"Soak your clothes and hair."));
    service.rows.push_back(header(L"Vehicle care"));
    service.rows.push_back(control(WashCar,L"Wash only",L"Wash the vehicle without repairing damage."));
    service.rows.push_back(control(FixTyres,L"Repair tyres",L"Repair punctures only."));
    service.rows.push_back(control(FixEngine,L"Repair engine",L"Restore engine health only."));
    service.rows.push_back(header(L"Lights & windows"));
    service.rows.push_back(control(Hazards,L"Hazard lights",L"Switch both indicators together."));
    service.rows.push_back(control(Cabin,L"Cabin light",L"Light up the interior."));
    service.rows.push_back(control(OpenGlass,L"Lower windows",L"Lower all windows."));
    service.rows.push_back(control(CloseGlass,L"Raise windows",L"Raise the front and rear side windows."));
    world.rows.push_back(control(FreezeWeather,L"Hold weather",L"Freeze the current sky. Changes apply instantly while held."));
    world.rows.push_back(control(Fade,L"Transition",L"Duration for the next weather change when unlocked."));
    world.rows.push_back(header(L"Time"));
    world.rows.push_back(control(DayPart,L"Day part",L"Jump to 06, 12, 18 or midnight."));
    world.rows.push_back(control(Hour,L"Hour",L"Jump one hour at a time, keeping the minutes."));
    world.rows.push_back(control(Minute,L"Minute",L"Adjust the clock one minute at a time."));
    world.rows.push_back(control(FreezeTime,L"Pause clock",L"Stop the clock while the world keeps moving."));
    world.rows.push_back(control(Pace,L"Clock speed",L"Change the length of a game minute."));
    world.rows.push_back(header(L"Street life"));
    world.rows.push_back(control(Traffic,L"Traffic",L"Density of newly arriving vehicles."));
    world.rows.push_back(control(Parked,L"Parked vehicles",L"Density of newly parked vehicles."));
    world.rows.push_back(control(Crowds,L"Pedestrians",L"Density of newly appearing pedestrians."));
    world.rows.push_back(control(ResetWorld,L"Restore world",L"Release weather, clock and density controls. Keep the current time."));
    for (int i=0;i<int(std::size(scenes));++i)
        scenesTab.rows.push_back(control(ScenePick,scenes[i].name,L"",i));
    for (int i=0;i<int(std::size(climates));++i)
        weatherTab.rows.push_back(control(WeatherPick,climates[i].name,L"",i));
    pages_.push_back(body);
    pages_.push_back(service);
    pages_.push_back(scenesTab);
    pages_.push_back(weatherTab);

    Tab vehicle{L"Vehicle", Icon::Car, {}};
    auto& v = vehicle.rows;
    v.push_back(header(L"Quick access"));
    v.push_back(page(3, L"Spawn a vehicle", L"Any of the game's vehicles, 5 m in front of you."));
    v.push_back(action(Act::EnterNearest, L"Into the nearest vehicle", L"The nearest vehicle within 50 m, you at the wheel."));
    v.push_back(action(Act::Repair, L"Repair and wash", L"Body, engine, tank and tyres as new, and clean."));
    v.push_back(action(Act::Flip, L"Flip upright", L"On its wheels again, facing the same way."));
    v.push_back(header(L"Customization"));
    v.push_back(page(1, L"Paint & styling", L"Paint, window tint, neon, wheels and rims, put on the vehicle you are in."));
    v.push_back(page(2, L"Performance parts", L"Engine, transmission, brakes and suspension parts from the game's catalogue.",
                     L"Parts by number: what each one does is still being found out."));
    v.push_back(page(6,L"Service & comfort",L"Separate repairs, lights and windows."));
    v.push_back(header(L"Handling"));
    v.push_back(feature(Kind::Slider, kVehPower, L"Engine power", L"How hard it pulls: x1 as the game made it, up to x10."));
    v.push_back(feature(Kind::Slider, kVehTop, L"Top speed", L"How fast it can go at most: 100 % as made, up to three times that."));
    v.push_back(feature(Kind::Slider, kVehGrip, L"Grip",
                        L"How much the tyres hold the road: less slides and drifts, more sticks in every corner."));
    v.push_back(live(Kind::Live, kCruise, L"Cruise control",
                     L"Your speed, live. Type one to be at it at once; 5 pins the speed: it is held on the road until you brake (S or Space)."));
    v.push_back(feature(Kind::Toggle, kNitro, L"Nitro (Shift)", L"Hold Shift while you drive for a push forward, up to about 400 km/h."));
    v.push_back(feature(Kind::Slider, kVehGravity, L"Gravity in the air",
                        L"How hard jumps pull you back down: 100 % as in the game, 0 % you float on."));
    v.push_back(header(L"Maintenance"));
    {
        Row r = live(Kind::Live, kVehBody, L"Body",
                     L"The body's health, live. Type a value to set it; 5 pins it: dents and scrapes don't stay.");
        v.push_back(r);
        v.push_back(live(Kind::Live, kVehEngine, L"Engine",
                         L"The engine's health, live. 5 pins it: it never smokes, stalls or burns."));
    }
    v.push_back(feature(Kind::Toggle, kVehRepair, L"Auto repair", L"Any damage is gone again within half a second."));
    v.push_back(feature(Kind::Toggle, kVehClean, L"Always clean", L"Dirt and mud never stay on it."));
    v.push_back(header(L"Safety"));
    v.push_back(feature(Kind::Toggle, kVehGod, L"Indestructible", L"No damage, no dents, tyres that don't burst, no fire in the tank."));
    v.push_back(feature(Kind::Toggle, kSeatbelt, L"Seatbelt", L"You are never thrown off a bike or through the windscreen."));
    v.push_back(feature(Kind::Toggle, kVehLock, L"Locked", L"Nobody else gets in."));
    v.push_back(header(L"Vehicle controls"));
    v.push_back(action(Act::Engine, L"Toggle engine", L"Switches the engine off, and on again."));
    v.push_back(feature(Kind::Toggle, kVehEngineOn, L"Engine keeps running", L"When you get out, the engine stays on."));
    v.push_back(action(Act::Doors, L"Doors open and shut", L"Opens every door, hood and trunk; again shuts them."));
    {
        Row r = feature(Kind::Choice, kVehLights, L"Lights", L"Headlights as the game switches them, always on, or off.");
        r.options = {L"As in the game", L"Always on", L"Off"};
        v.push_back(r);
    }
    v.push_back(header(L"Maneuvers"));
    v.push_back(action(Act::Boost, L"Boost", L"About 55 km/h more, at once."));
    v.push_back(action(Act::VehJump, L"Jump", L"Up into the air, keeping your speed."));
    v.push_back(action(Act::Stop, L"Stop", L"Standing still at once."));
    v.push_back(header(L"Other actions"));
    v.push_back(action(Act::Explode, L"Explode", L"Blows the vehicle up.", L"Hurts you unless you are Invincible"));
    {
        Row r = row(Kind::Reset, L"Reset this tab", L"Everything on this tab back to the game's own values, and nothing pinned.");
        r.setting = "reset.vehicle";
        v.push_back(r);
    }

    Tab hud{L"HUD", Icon::Hud, {}};
    auto& u = hud.rows;
    auto hudToggle = [&](const char* key, const wchar_t* label, const wchar_t* help) {
        Row r = row(Kind::Toggle, label, help);
        r.setting = std::string("hud.") + key;
        u.push_back(r);
    };
    auto hudChoice = [&](const char* key, const wchar_t* label, const wchar_t* help, std::vector<std::wstring> options,
                         std::vector<std::string> values) {
        Row r = row(Kind::Choice, label, help);
        r.setting = std::string("hud.") + key;
        r.options = std::move(options);
        r.values = std::move(values);
        u.push_back(r);
    };
    u.push_back(header(L"Shown while LuzMenu is closed"));
    hudToggle("speed", L"Speedometer", L"How fast you go, on foot and in a vehicle, measured from your position.");
    hudToggle("coords", L"Position", L"Where you are: X, Y, height and the direction you face.");
    hudToggle("fps", L"Frame rate", L"The game's frames a second, counted from its own frame counter.");
    hudToggle("wanted", L"Wanted timer", L"While you are wanted: your stars and how long the chase has lasted; after it, how long it took.");
    hudToggle("pins", L"Pinned values", L"What LuzMenu holds for you now: every pinned value with its number.");
    hudToggle("vitals", L"Health and stamina", L"Two live bars with the current values.");
    u.push_back(header(L"Look"));
    hudChoice("dial", L"Speedometer style", L"Choose a circular dial or a compact digital display.",
              {L"Dial", L"Compact"}, {"dial", "compact"});
    hudToggle("vehiclesOnly", L"Only in vehicles", L"Hide the speedometer on foot.");
    hudChoice("unit", L"Speed unit", L"Kilometres or miles an hour.", {L"km/h", L"mph"}, {"kmh", "mph"});
    hudChoice("place", L"Where", L"Where on the right edge the HUD sits.", {L"Top", L"Middle", L"Bottom"},
              {"top", "middle", "bottom"});
    hudChoice("size", L"Size", L"How big the HUD is drawn.", {L"Small", L"Normal", L"Large"}, {"small", "normal", "large"});

    Tab settings{L"Settings", Icon::Settings, {}};
    auto& s = settings.rows;
    s.push_back(header(L"General"));
    {
        Row r = row(Kind::Choice, L"Language", L"The language of LuzMenu. Automatic follows Windows.");
        r.setting = "luzmenu.language";
        r.options = {L"Automatic", L"English", L"Deutsch"};
        s.push_back(r);
    }
    {
        Row r = row(Kind::Toggle, L"Restore at start",
                    L"Values you changed and values you pinned are set again at the next start.");
        r.setting = "luzmenu.restore";
        s.push_back(r);
    }
    s.push_back(header(L"Keys"));
    {
        Row r = row(Kind::KeyBind, L"Open LuzMenu", L"Opens and closes LuzMenu. Luz warns when another mod uses the same key.");
        r.setting = "keys.open";
        s.push_back(r);
    }
    Tab travel{L"Teleport", Icon::Place, {}};
    auto& routes = travel.rows;
    routes.push_back(header(L"Quick access"));
    routes.push_back(action(Act::Waypoint,L"Map waypoint",L"Travel to the marked location."));
    routes.push_back(action(Act::ReturnTrip,L"Previous location",L"Return to where the last trip started."));
    routes.push_back(header(L"Saved places"));
    for (int i=0; i<5; ++i) {
        Row place = row(Kind::Destination,L"",L"Travel with your current vehicle.");
        place.slot = i;
        place.label = L"Spot 0" + std::to_wstring(i+1);
        routes.push_back(place);
    }
    routes.push_back(header(L"Mission locations"));
    const wchar_t* ranges[] = {L"A – B",L"C – D",L"E – L",L"M – R",L"S – T",L"U – Z"};
    for (int group=0; group<6; ++group) {
        Tab sub{ranges[group],Icon::Place,{}};
        for (int i=0; i<int(std::size(kLandmarks)); ++i) {
            const auto& spot = kLandmarks[i];
            const unsigned char ch = spot.name[0];
            const int bucket = ch > 'Z' ? 0 : ch <= 'B' ? 0 : ch <= 'D' ? 1 : ch <= 'L' ? 2 :
                               ch <= 'R' ? 3 : ch <= 'T' ? 4 : 5;
            if (bucket != group) continue;
            Row dest = row(Kind::Destination,L"",L"Travel with your current vehicle.");
            dest.slot = i+5;
            dest.label = wide(spot.name);
            sub.rows.push_back(dest);
        }
        Row link = page(int(pages_.size()),ranges[group],L"Browse mission start locations.");
        link.label += L"   ·   " + std::to_wstring(sub.rows.size());
        routes.push_back(link);
        pages_.push_back(std::move(sub));
    }
    tabs_ = {player, vehicle, Tab{L"Weapons", Icon::Mods, {}}, travel, world, hud, settings};
}

void MenuScreen::loadIni(bool atStart) {
    std::string l = iniGet(ini_, "luzmenu.language", "auto");
    if (l != "en" && l != "de") l = "auto";
    langSetting_ = l;
    lang_ = l == "auto" ? (PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN ? "de" : "en") : l;
    const auto favorites = iniGet(ini_, "inventory.favorites", "");
    starred_.reset();
    for (size_t i = 0; i < catalogEntries().size(); ++i) {
        const auto key = std::to_string(catalogEntries()[i].key);
        const auto value = iniGet(ini_, "inventory0.item" + key, "");
        const bool legacy = favorites.find("," + key + ",") != std::string::npos;
        starred_.set(i, value.empty() ? legacy : ((value.back() - '0') & 1) != 0);
    }
    refreshInventory();
    for (int i=0; i<5; ++i) {
        Location point{};
        const auto text = iniGet(ini_, "travel.spot"+std::to_string(i+1), "");
        saved_[i] = sscanf_s(text.c_str(),"%f,%f,%f",&point.x,&point.y,&point.z)==3 && point.valid() ? point : Location{};
    }
    restore_ = iniGet(ini_, "luzmenu.restore", "1") != "0";
    int open = vkFromName(iniGet(ini_, "keys.open", "F2"));
    openVk_ = open ? open : VK_F2;
    auto pick = [&](const char* key, std::initializer_list<const char*> values, int def) {
        const std::string v = iniGet(ini_, key, "");
        int i = 0;
        for (const char* x : values) {
            if (v == x) return i;
            i++;
        }
        return def;
    };
    hud_.speed = iniGet(ini_, "hud.speed", "0") == "1";
    hud_.coords = iniGet(ini_, "hud.coords", "0") == "1";
    hud_.fps = iniGet(ini_, "hud.fps", "0") == "1";
    hud_.wanted = iniGet(ini_, "hud.wanted", "0") == "1";
    hud_.pins = iniGet(ini_, "hud.pins", "0") == "1";
    hud_.vitals = iniGet(ini_, "hud.vitals", "0") == "1";
    hud_.vehiclesOnly = iniGet(ini_, "hud.vehiclesOnly", "0") == "1";
    hud_.dial = pick("hud.dial", {"dial", "compact"}, 0);
    hud_.unit = pick("hud.unit", {"kmh", "mph"}, 0);
    hud_.place = pick("hud.place", {"top", "middle", "bottom"}, 0);
    hud_.size = pick("hud.size", {"small", "normal", "large"}, 1);
    spawnGetIn_ = iniGet(ini_, "spawn.getIn", "1") != "0";
    hudAny_ = hudOn();
    if (hudAny_) wake();
    const bool fresh = atStart && !restore_;
    for (int f = 0; f < kFeatureCount; f++) {
        const Range& r = kFeatureRange[f];
        shared_->want[f] = fresh ? r.game : iniValue(iniGet(ini_, std::string(featureSection(f)) + kFeatureKeys[f]), r, r.game);
    }
    for (int i = 0; i < kLiveCount; i++) {
        Range r = kLiveRange[i];
        if (i == kHealth) r.hi = INT_MAX;  // its top is known only in game
        shared_->pinned[i] = fresh ? kUnpinned : iniValue(iniGet(ini_, std::string("pin.") + kLiveKeys[i]), r, kUnpinned);
    }
}

// The file's last write time, to tell another program's change from LuzMenu's own.
static ULONGLONG writeTime(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a)) return 0;
    return (static_cast<ULONGLONG>(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime;
}

void MenuScreen::noteOwnWrite() { iniTime_ = writeTime(ini_); }

// LuzMenu.ini changed by something else (Luz, by hand): read it again. Twice a second.
void MenuScreen::watchIni(double t) {
    if (t < nextWatch_) return;
    nextWatch_ = t + 0.5;
    ULONGLONG now = writeTime(ini_);
    if (now == iniTime_) return;
    iniTime_ = now;
    loadIni(false);
}

std::wstring MenuScreen::tr(const std::wstring& en) const {
    if (lang_ != "de") return en;
    const auto& t = german();
    auto it = t.find(en);
    return it == t.end() ? en : it->second;
}

// ---- Values -----------------------------------------------------------------------------------------------------

void MenuScreen::writeIni(const std::string& key, const std::string& v) {
    if (!iniSet(ini_, key, v)) {
        status_ = tr(L"Could not write LuzMenu.ini");
        statusTone_ = Tone::Error;
    }
    noteOwnWrite();
}

void MenuScreen::setFeature(int f, int v) {
    v = clampTo(kFeatureRange[f], v);
    shared_->want[f] = v;
    writeIni(std::string(featureSection(f)) + kFeatureKeys[f], iniText(v, kFeatureRange[f].unit));
}

void MenuScreen::pin(int l, int v) {
    shared_->pinned[l] = v;
    writeIni(std::string("pin.") + kLiveKeys[l], v == kUnpinned ? "" : iniText(v, kLiveRange[l].unit));
}

// A live value set from the card: held there if it is pinned, else set once.
void MenuScreen::setLive(int l, int v, double t) {
    edited_[l] = v;
    editedAt_[l] = t;
    if (shared_->pinned[l] != kUnpinned) pin(l, v);
    else shared_->post({Act::SetLive, l, v});
}

void MenuScreen::setSetting(const Row& r, const std::string& v) {
    if (!iniSet(ini_, r.setting, v)) {
        status_ = tr(L"Could not write LuzMenu.ini");
        statusTone_ = Tone::Error;
        return;
    }
    noteOwnWrite();
    loadIni(false);
    status_ = tr(L"Applied");
    statusTone_ = Tone::Success;
    if (r.setting.starts_with("hud.")) {
        const auto label = tr(r.label);
        const int n = rowValue(r, 0);
        const auto value = r.kind == Kind::Toggle ? tr(n ? L"On" : L"Off") : tr(r.options[n]);
        feed().post(label.c_str(), value.c_str(), statusTone_, Icon::Hud, false);
    }
}

Range MenuScreen::rangeOf(const Row& r) const {
    if (r.feature >= 0) return kFeatureRange[r.feature];
    if (r.live >= 0) return liveRange(snap_, r.live);
    return {0, static_cast<int>(r.options.size()) - 1, 1, 0, Unit::Count};
}

// The row's value now; a live one as the card last set it, pinned it, or the game shows it (-1: not known).
int MenuScreen::rowValue(const Row& r, double t) const {
    if (r.feature >= 0) return shared_->want[r.feature];
    if (r.live >= 0) {
        if (t - editedAt_[r.live] < kEditShown) return edited_[r.live];
        const int p = shared_->pinned[r.live];
        return p != kUnpinned ? p : liveValue(snap_, r.live);
    }
    if (r.setting == "luzmenu.restore") return restore_ ? 1 : 0;
    if (r.setting == "spawn.getIn") return spawnGetIn_ ? 1 : 0;
    if (r.kind == Kind::Pick) return pickValue(r);
    if (r.setting == "hud.speed") return hud_.speed;
    if (r.setting == "hud.coords") return hud_.coords;
    if (r.setting == "hud.fps") return hud_.fps;
    if (r.setting == "hud.wanted") return hud_.wanted;
    if (r.setting == "hud.pins") return hud_.pins;
    if (r.setting == "hud.vitals") return hud_.vitals;
    if (r.setting == "hud.vehiclesOnly") return hud_.vehiclesOnly;
    if (r.setting == "hud.dial") return hud_.dial;
    if (r.setting == "hud.unit") return hud_.unit;
    if (r.setting == "hud.place") return hud_.place;
    if (r.setting == "hud.size") return hud_.size;
    if (r.setting == "luzmenu.language") {
        for (int i = 0; i < 3; i++)
            if (langSetting_ == kLangValues[i]) return i;
    }
    return 0;
}

bool MenuScreen::rowActive(const Row& r) const {
    if (r.kind == Kind::Control) {
        const auto& w = snap_.session;
        switch (r.slot) {
        case FreezeTime: return w.paused;
        case FreezeWeather: return w.hold;
        case Cabin: return w.cabin;
        case Hazards: return w.hazards;
        case Traffic: return w.traffic!=100;
        case Parked: return w.parked!=100;
        case Crowds: return w.crowds!=100;
        case Pace: return w.pace!=2;
        case ScenePick: return r.page==w.scene;
        case WeatherPick: return r.page==w.weather;
        default: return false;
        }
    }
    if (r.feature >= 0) return shared_->want[r.feature] != kFeatureRange[r.feature].game;
    if (r.live >= 0) return shared_->pinned[r.live] != kUnpinned;
    if (r.kind == Kind::Pick) return (r.pick == Pick::Look || r.pick == Pick::Part) && pickValue(r) >= 0;
    if (r.kind == Kind::Page) {
        for (const Row& x : pages_[r.page].rows)
            if (rowActive(x)) return true;
    }
    return false;
}

bool MenuScreen::vitalsKnown() const {
    for (int i = 0; i < 6; i++)
        if (liveValue(snap_, kVital0 + i) >= 0) return true;
    return false;
}

std::wstring MenuScreen::valueText(const Row& r, int v) const {
    if (v < 0) return L"–";
    const bool de = lang_ == "de";
    if (r.live == kHealth) return std::to_wstring(v) + L" / " + std::to_wstring(rangeOf(r).hi);
    return formatValue(v, rangeOf(r).unit, de);
}

Location MenuScreen::destination(const Row& r) const {
    if (r.kind == Kind::Action) return r.act == Act::Waypoint ? snap_.waypoint : snap_.previous;
    if (r.kind != Kind::Destination) return {};
    if (r.slot < 5) return saved_[r.slot];
    const auto& m = kLandmarks[r.slot-5];
    return {m.x,m.y,m.z};
}

void MenuScreen::saveSpot(int slot, bool clear, double t) {
    const Location here{snap_.x,snap_.y,snap_.z};
    if (!clear && (!snap_.inWorld || !snap_.posKnown || !here.valid() || snap_.traveling))
        return say(tr(L"Travel unavailable"),Tone::Warning,t);
    char value[96]{};
    if (!clear) sprintf_s(value,"%.4f,%.4f,%.4f",here.x,here.y,here.z);
    if (!iniSet(ini_, "travel.spot"+std::to_string(slot+1),value))
        return say(tr(L"Could not write LuzMenu.ini"),Tone::Error,t);
    noteOwnWrite();
    saved_[slot] = clear ? Location{} : here;
    auto msg = tr(clear ? L"Location cleared" : L"Location saved");
    say(msg,Tone::Success,t);
    feed().post(L"LUZMENU",msg.c_str(),Tone::Success,Icon::Place,false);
}

std::wstring MenuScreen::filterName(int index) const {
    if (index == 0) return tr(L"Owned");
    if (index == 1) return tr(L"Favorites");
    if (index == 2) return lang_ == "de" ? L"Alle" : L"All";
    return tr(wide(kWeapons[index - 3].title));
}

void MenuScreen::refreshInventory(int focus) {
    auto& list = tabs_[2].rows;
    list.clear();
    auto add = [&](Kind kind, const wchar_t* name, int slot = -1) {
        Row r{};
        r.kind = kind;
        r.label = name;
        r.slot = slot;
        r.help = kind == Kind::Filter ? L"Press 5 for all views or use 4 and 6." : L"Add or remove a favorite.";
        list.push_back(r);
    };
    add(Kind::Header, L"Inventory");
    add(Kind::Filter, L"View");
    if (tab_ == 2 && page_ < 0) sel_ = 1;
    const auto& entries = catalogEntries();
    for (int pass = 0; pass < 2; ++pass) {
        int last = -1;
        for (int i = 0; i < int(entries.size()); ++i) {
            const auto& item = entries[i];
            if (starred_[i] != (pass == 0)) continue;
            if (inventoryFilter_ == 0 && (!snap_.inventoryReady || !snap_.owned[i])) continue;
            if (inventoryFilter_ == 1 && !starred_[i]) continue;
            if (inventoryFilter_ >= 3 && item.group != inventoryFilter_ - 3) continue;
            if (pass == 0 && last < 0) add(Kind::Header, L"Favorites");
            if (pass == 1 && last != item.group) add(Kind::Header, wide(kWeapons[item.group].title).c_str());
            last = item.group;
            if (tab_ == 2 && page_ < 0 && focus == i) sel_ = int(list.size());
            add(Kind::Inventory, wide(item.name).c_str(), i);
        }
    }
}

// ---- The vehicle tab's lists ------------------------------------------------------------------------------------

// Keep the entry toggle and category picker fixed at the start of the list.
void MenuScreen::showModels(size_t count) {
    auto& rows = pages_[3].rows;
    const auto& models = vehicleCatalog()[spawnGroup_].models;
    count = std::min(count, models.size());
    rows.resize(2);
    for (size_t i = 0; i < count; ++i) {
        Row item{};
        item.kind = Kind::Action;
        item.act = Act::Spawn;
        item.slot = models[i];
        item.label = vehicleName(item.slot);
        item.help = L"Spawn this vehicle immediately.";
        rows.push_back(item);
    }
    if (count < models.size()) {
        Row more{};
        more.kind = Kind::More;
        more.label = L"More";
        more.help = L"Show the next models in this category.";
        rows.push_back(more);
    }
}

int MenuScreen::pickCount(const Row& r) const {
    switch (r.pick) {
    case Pick::Look: return kLooks[r.slot].count;
    case Pick::Part: return kPerf[r.slot].count;
    case Pick::Group: return static_cast<int>(vehicleCatalog().size());
    }
    return 0;
}

int MenuScreen::pickValue(const Row& r) const {
    switch (r.pick) {
    case Pick::Look: return lookSel_[r.slot];
    case Pick::Part: return partSel_[r.slot];
    case Pick::Group: return spawnGroup_;
    }
    return -1;
}

std::wstring MenuScreen::pickName(const Row& r, int v) const {
    if (v < 0) return L"–";
    switch (r.pick) {
    case Pick::Look: {
        const LookSlot& s = kLooks[r.slot];
        if (s.names && s.names[v]) return wide(s.names[v]);
        return L"#" + std::to_wstring(v + 1);
    }
    case Pick::Part: return L"#" + std::to_wstring(v + 1);
    case Pick::Group: return lang_ == "de" ? vehicleCatalog()[v].de : vehicleCatalog()[v].en;
    }
    return L"";
}

void MenuScreen::setPick(Row& r, int v) {
    const int n = pickCount(r);
    if (n <= 0) return;
    v = ((v % n) + n) % n;
    switch (r.pick) {
    case Pick::Look:
    case Pick::Part:
        if (!snap_.vehicle) {
            say(tr(L"Get in a vehicle first"), Tone::Warning, last_);
            return;
        }
        (r.pick == Pick::Look ? lookSel_ : partSel_)[r.slot] = v;
        shared_->post({r.pick == Pick::Look ? Act::SetLook : Act::SetPart, r.slot, v});
        break;
    case Pick::Group:
        if (spawnGroup_ == v) break;
        spawnGroup_ = v;
        showModels();
        break;
    }
}

bool MenuScreen::vehicleRow(const Row& r) const {
    if (r.live == kVehBody || r.live == kVehEngine || r.live == kCruise) return true;
    if (r.kind == Kind::Pick) return r.pick == Pick::Look || r.pick == Pick::Part;
    if (r.kind != Kind::Action) return false;
    switch (r.act) {
    case Act::Repair: case Act::Flip: case Act::Boost: case Act::VehJump: case Act::Stop: case Act::Engine:
    case Act::Doors: case Act::Explode: return true;
    default: return false;
    }
}

// ---- Input ------------------------------------------------------------------------------------------------------

void MenuScreen::key(Key k, int vk) {
    if (k == Key::Open) {
        if (capturing_) return;
        want_ = !want_;
    } else {
        if (!want_) return;
        std::lock_guard<std::mutex> lock(keysLock_);
        keys_.emplace_back(k, vk);
        pending_ = true;
    }
    wake();
}

std::vector<MenuScreen::Row>& MenuScreen::rows() { return page_ >= 0 ? pages_[page_].rows : tabs_[tab_].rows; }

bool MenuScreen::selectable(const Row& r) const { return r.kind != Kind::Header; }

void MenuScreen::moveSel(int dir) {
    status_.clear();
    auto& rs = rows();
    const int n = static_cast<int>(rs.size());
    for (int i = 1; i <= n; i++) {
        int j = ((sel_ + dir * i) % n + n) % n;
        if (selectable(rs[j])) {
            sel_ = j;
            return;
        }
    }
}

void MenuScreen::say(const std::wstring& text, Tone tone, double t) {
    status_ = text;
    statusTone_ = tone;
    statusAt_ = t;
    if (tone==Tone::Pin) feed().post(L"LUZMENU",text.c_str(),tone,Icon::Pin,false);
}

bool MenuScreen::typeable(const Row& r) const {
    return r.kind == Kind::Slider || r.kind == Kind::Stars || r.kind == Kind::Pick || (r.kind == Kind::Live && r.settable);
}

// 4 and 6.
void MenuScreen::change(Row& r, int dir, double t) {
    if (r.kind==Kind::Control) {
        if (r.slot<=Fade && snap_.inWorld) {
            if (r.slot==Fade && snap_.session.hold)
                return say(lang_=="de"?L"Zuerst Wetter freigeben":L"Release weather first",Tone::Info,t);
            shared_->post({Act::Control,r.slot,dir});
        }
        return;
    }
    switch (r.kind) {
    case Kind::Filter: {
        const int count = 3 + int(std::size(kWeapons));
        inventoryFilter_ = (inventoryFilter_ + dir + count) % count;
        refreshInventory();
        list_.reset();
        return;
    }
    case Kind::Toggle: {
        const int now = rowValue(r, t), v = dir > 0 ? 1 : 0;
        if (v == now) return;
        if (r.feature >= 0) setFeature(r.feature, v);
        else setSetting(r, v ? "1" : "0");
        break;
    }
    case Kind::Choice: {
        const int n = static_cast<int>(r.options.size());
        const int v = ((rowValue(r, t) + dir) % n + n) % n;
        if (r.feature >= 0) setFeature(r.feature, v);
        else setSetting(r, r.values.empty() ? kLangValues[v] : r.values[v]);
        break;
    }
    case Kind::Slider:
    case Kind::Stars:
    case Kind::Live: {
        if (r.kind == Kind::Live && !r.settable) {
            say(tr(L"Only pinning works here: 5"), Tone::Info, t);
            return;
        }
        if (r.live == kCash && !snap_.hasCashSet) {
            say(tr(L"This LuzHook can't set cash"), Tone::Warning, t);
            return;
        }
        if (vehicleRow(r) && !snap_.vehicle) {
            say(tr(L"Get in a vehicle first"), Tone::Warning, t);
            return;
        }
        const int now = rowValue(r, t);
        if (now < 0) {
            say(tr(L"The game gives no value to read here"), Tone::Warning, t);
            return;
        }
        const int v = nudge(rangeOf(r), now, dir, nudges_);
        if (v == now) return;
        status_.clear();
        if (r.feature >= 0) setFeature(r.feature, v);
        else setLive(r.live, v, t);
        break;
    }
    case Kind::Pick: {
        const int now = pickValue(r);
        setPick(r, now < 0 ? (dir > 0 ? 0 : pickCount(r) - 1) : now + dir);
        break;
    }
    default: break;
    }
}

// 5 and Enter.
void MenuScreen::select(Row& r, double t) {
    if (r.kind==Kind::Control) {
        if (!snap_.inWorld) return say(tr(L"WAITING FOR THE GAME"),Tone::Warning,t);
        if (r.slot<=Fade) return change(r,1,t);
        shared_->post({Act::Control,r.slot,r.page});
        return;
    }
    switch (r.kind) {
    case Kind::Toggle:
    case Kind::Choice: {
        if (r.kind == Kind::Toggle) change(r, rowValue(r, t) ? -1 : 1, t);
        else change(r, 1, t);
        break;
    }
    case Kind::Slider:
    case Kind::Stars:
        if (r.feature >= 0) {  // between the game's value and your own
            const int now = shared_->want[r.feature], game = kFeatureRange[r.feature].game;
            if (now != game) {
                r.last = now;
                setFeature(r.feature, game);
            } else {
                setFeature(r.feature, r.last >= 0 ? r.last : kFirstOwn[r.feature]);
            }
            break;
        }
        [[fallthrough]];
    case Kind::Live: {
        if (shared_->pinned[r.live] != kUnpinned) {
            pin(r.live, kUnpinned);
            say(tr(L"Unpinned"), Tone::Info, t);
            break;
        }
        int v = r.settable ? rowValue(r, t) : kLiveRange[r.live].hi;
        if (v < 0) v = kLiveRange[r.live].game;  // not readable: pinned at the game's full value
        if (r.live == kHealth && v < 1) {
            say(tr(L"The game gives no value to read here"), Tone::Warning, t);
            break;
        }
        pin(r.live, v);
        say(tr(L"Pinned") + L"  ·  " + valueText(r, v), Tone::Pin, t);
        break;
    }
    case Kind::Filter:
    case Kind::Pick: {
        if (r.kind == Kind::Pick && r.pick != Pick::Group) {
            change(r, 1, t);
            break;
        }
        auto& browser = pages_[4];
        const bool inv = r.kind == Kind::Filter;
        const int count = inv ? 3 + int(std::size(kWeapons)) : pickCount(r);
        browser.name = inv ? L"View" : L"Category";
        browser.rows.clear();
        for (int i = 0; i < count; ++i) {
            Row item{};
            item.kind = Kind::Catalog;
            item.pick = r.pick;
            item.label = inv ? filterName(i) : pickName(r, i);
            item.help = L"Select to apply. Back keeps your previous choice.";
            browser.rows.push_back(item);
        }
        page_ = 4;
        sel_ = inv ? inventoryFilter_ : pickValue(r);
        pageAt_ = t;
        pageDir_ = 1;
        list_.reset();
        break;
    }
    case Kind::Inventory: {
        const int id = r.slot;
        const auto key = "inventory0.item" + std::to_string(catalogEntries()[id].key);
        if (!iniSet(ini_, key, starred_[id] ? "0" : "1"))
            return say(tr(L"Could not write LuzMenu.ini"), Tone::Error, t);
        noteOwnWrite();
        starred_.flip(id);
        feed().post(L"LUZMENU", (tr(L"Favorites") + (starred_[id] ? L" + " : L" − ") + r.label).c_str(), Tone::Success, Icon::Star, false);
        refreshInventory(id);
        return;
    }
    case Kind::More:
        showModels(static_cast<size_t>(sel_ - 2) + 7);
        break;
    case Kind::Catalog:
        if (tab_ == 2) {
            inventoryFilter_ = sel_;
            page_ = -1;
            refreshInventory();
        } else {
            setPick(r, sel_);
            page_ = 3;
        }
        sel_ = 1;
        pageAt_ = t;
        pageDir_ = -1;
        list_.reset();
        break;
    case Kind::Destination:
    case Kind::Action:
        if (tab_ == 3) {
            if (snap_.traveling || !snap_.inWorld || !snap_.hasNatives)
                return say(tr(L"Travel unavailable"),Tone::Warning,t);
            const auto point = destination(r);
            if (r.kind == Kind::Destination && r.slot<5 && !point.valid()) return saveSpot(r.slot,false,t);
            if (!point.valid() && r.act != Act::Waypoint) return say(tr(L"No destination"),Tone::Warning,t);
            status_.clear();
            if (r.kind == Kind::Destination) shared_->post({Act::Travel,r.slot<5?1:0,0,point});
            else shared_->post({r.act});
            return;
        }
        if (vehicleRow(r) && !snap_.vehicle) {
            say(tr(L"Get in a vehicle first"), Tone::Warning, t);
            break;
        }
        if (r.act == Act::AddCash) cashBefore_ = snap_.cash, cashAfter_ = -1;
        if (r.act == Act::Spawn) shared_->post({Act::Spawn, spawnGetIn_ ? 1 : 0, r.slot});
        else shared_->post({r.act});
        break;
    case Kind::Reset: {
        const bool veh = r.setting == "reset.vehicle";
        if (veh && (snap_.session.cabin || snap_.session.hazards)) shared_->post({Act::Control,ResetLights});
        auto vehLive = [](int l) { return l == kVehBody || l == kVehEngine || l == kCruise; };
        for (int f = 0; f < kFeatureCount; f++)
            if ((f >= kVehFirst) == veh && shared_->want[f] != kFeatureRange[f].game) setFeature(f, kFeatureRange[f].game);
        for (int l = 0; l < kLiveCount; l++)
            if (vehLive(l) == veh && shared_->pinned[l] != kUnpinned) pin(l, kUnpinned);
        say(tr(L"Everything on this tab is back to the game's"), Tone::Success, t);
        break;
    }
    case Kind::KeyBind: capturing_ = true; break;
    case Kind::Page:
        if ((r.page == 1 || r.page == 2 || r.page == 6) && !snap_.vehicle) {
            say(tr(L"Get in a vehicle first"), Tone::Warning, t);
            break;
        }
        if (r.page == 0 && !vitalsKnown()) {
            say(tr(L"The game keeps no vitals for you now"), Tone::Warning, t);
            break;
        }
        pageSel_ = sel_;
        page_ = r.page;
        sel_ = -1;
        moveSel(1);
        pageAt_ = t;
        pageDir_ = 1;
        list_.reset();
        break;
    default: break;
    }
}

// Del: the game's own value back.
void MenuScreen::toDefault(Row& r, double t) {
    if (r.kind==Kind::Destination && r.slot<5 && saved_[r.slot].valid()) return saveSpot(r.slot,true,t);
    if (r.feature >= 0) {
        const int now = shared_->want[r.feature], game = kFeatureRange[r.feature].game;
        if (now == game) return;
        if (r.kind == Kind::Slider || r.kind == Kind::Stars) r.last = now;
        setFeature(r.feature, game);
    } else if (r.live >= 0 && shared_->pinned[r.live] != kUnpinned) {
        pin(r.live, kUnpinned);
        say(tr(L"Unpinned"), Tone::Info, t);
    }
}

void MenuScreen::commitTyped(Row& r, double t) {
    typing_ = false;
    int v = 0;
    if (r.kind == Kind::Pick) {  // its number, from 1
        if (!parseTyped(typed_, {1, pickCount(r), 1, 1, Unit::Count}, v)) {
            say(tr(L"Not a number"), Tone::Error, t);
            return;
        }
        status_.clear();
        setPick(r, v - 1);
        return;
    }
    if (!parseTyped(typed_, rangeOf(r), v)) {
        say(tr(L"Not a number"), Tone::Error, t);
        return;
    }
    status_.clear();
    if (r.feature >= 0) setFeature(r.feature, v);
    else if (r.live >= 0) setLive(r.live, v, t);
}

void MenuScreen::switchTab(int index, double t) {
    pageDir_ = index > tab_ ? 1 : -1;
    tab_ = index;
    page_ = -1;
    pageAt_ = t;
    list_.reset();
    status_.clear();
    sel_ = 0;
    moveSel(1);
}

void MenuScreen::onKey(Key k, int vk, double t) {
    if (!isOpen_) return;
    auto& rs = rows();
    if (sel_ < 0 || sel_ >= static_cast<int>(rs.size())) return;
    Row& r = rs[sel_];

    // Typing a value: digits, one back, take it, or drop it. Anything else drops it too, then does what it does.
    if (k == Key::Char) {
        if (!typing_) {
            if (!typeable(r)) return;
            typing_ = true;
            typed_.clear();
        }
        if (typed_.size() < 11) typed_ += static_cast<wchar_t>(vk);
        return;
    }
    if (typing_) {
        if (k == Key::Erase) {
            if (!typed_.empty()) typed_.pop_back();
            if (typed_.empty()) typing_ = false;
            return;
        }
        if (k == Key::Select) return commitTyped(r, t);
        typing_ = false;
        if (k == Key::Cancel || k == Key::Back) return;
    }
    if (k == Key::Erase || k == Key::Cancel) k = Key::Back;

    if ((k == Key::TabPrev || k == Key::TabNext) && !capturing_) {
        const int n = static_cast<int>(tabs_.size());
        switchTab((tab_ + (k == Key::TabNext ? 1 : n - 1)) % n, t);
        return;
    }
    if (page_ == 4 || page_ == 7 || page_ == 8) {
        const int n = int(rs.size());
        const int step = k == Key::Up ? -3 : k == Key::Down ? 3 : k == Key::Left ? -1 : k == Key::Right ? 1 : 0;
        if (step) {
            sel_ = (sel_ + n + step) % n;
            return;
        }
    }
    if (k == Key::Back && r.kind == Kind::Inventory) {
        sel_ = 1;
        select(rs[1], t);
        return;
    }
    if (k == Key::Capture) {
        capturing_ = false;
        if (vk == VK_ESCAPE || vk == VK_BACK || vk == VK_GAMEPAD_B || vk == 0) return;
        setSetting(r, vkName(vk));
        return;
    }
    // Held 4 or 6 on the same row: bigger steps (the first repeat comes after the keyboard's delay).
    if (k == Key::Left || k == Key::Right) {
        if (k == lastNudge_ && sel_ == nudgeRow_ && t - nudgeAt_ < 0.6) nudges_++;
        else nudges_ = 0;
        lastNudge_ = k;
        nudgeRow_ = sel_;
        nudgeAt_ = t;
    }
    switch (k) {
    case Key::Up: moveSel(-1); return;
    case Key::Down: moveSel(1); return;
    case Key::Back:
        if (page_ >= 0) {
            sel_ = page_ == 4 ? 1 : pageSel_;
            page_ = page_ == 4 && tab_ == 1 ? 3 : -1;
            pageAt_ = t;
            pageDir_ = -1;
            list_.reset();
            status_.clear();
        } else {
            want_ = false;
        }
        return;
    case Key::Left: change(r, -1, t); return;
    case Key::Right: change(r, 1, t); return;
    case Key::Default: toDefault(r, t); return;
    case Key::Select: select(r, t); return;
    default: return;
    }
}

bool MenuScreen::active() { return want_ || amount_ > 0 || notices_.active() || hudAny_ || hudShown_ > 0; }

void MenuScreen::tick(double t) {
    notices_.start(false);
    if (t>=nextLook_) {
        const auto file = dir_ + L"\\settings\\Luz.ini";
        const auto stamp = writeTime(file);
        if (lookTime_ != stamp) {
            kit_.look.load(file);
            lookTime_ = stamp;
        }
        nextLook_ = t + 0.5;
    }
    if (want_ && !isOpen_) {
        isOpen_ = true;
        openedAt_ = t;
        pageAt_ = -10;
        list_.reset();
        status_.clear();
        capturing_ = false;
        typing_ = false;
        auto& rs = rows();
        if (sel_ < 0 || sel_ >= static_cast<int>(rs.size()) || !selectable(rs[sel_])) moveSel(1);
        cardLock_.claim();  // Luz closes
    } else if (!want_ && isOpen_) {
        isOpen_ = false;
        capturing_ = false;
        typing_ = false;
    } else if (isOpen_ && cardLock_.lost()) {
        want_ = false;  // Luz opened: one card at a time
    }
    if (t - statusAt_ > 3.2 && statusTone_ == Tone::Pin) status_.clear();
    watchIni(t);
    const auto oldOwned = snap_.owned;
    const bool ready = snap_.inventoryReady;
    snap_ = shared_->snapshot();
    if (ready != snap_.inventoryReady || oldOwned != snap_.owned) {
        const int focus = tab_ == 2 && sel_ >= 0 && sel_ < int(rows().size()) ? rows()[sel_].slot : -1;
        refreshInventory(focus);
    }
    if (snap_.vehicle && snap_.vehicleId != lookVehicle_) {  // another vehicle: its looks are not known
        lookVehicle_ = snap_.vehicleId;
        for (int& v : lookSel_) v = -1;
        for (int& v : partSel_) v = -1;
    }
    trackWanted(t);
    for (Result& r : shared_->takeResults()) {
        std::wstring text = tr(wide(r.what));
        const bool heal = r.what=="Healed";
        const bool cash = r.what.find("ash")!=std::string::npos;
        if (r.after!=r.before) {
            if (heal) text += L"  ·  " + std::to_wstring(r.before) + L" → " + std::to_wstring(r.after);
            else {
                cashBefore_=r.before;
                cashAfter_=r.after;
                text += L"  ·  " + dollars(r.before,lang_=="de") + L" → " + dollars(r.after,lang_=="de");
            }
        }
        const auto tone = r.ok ? Tone::Success : Tone::Error;
        if (want_) say(text,tone,t);
        const bool car = r.what.find("ehicle") != std::string::npos || r.what.find("ngine") != std::string::npos;
        const bool travel = r.what == "Arrived" || r.what.starts_with("Travel ") || r.what == "No destination" ||
                            r.what == "Set a waypoint first";
        feed().post(L"LUZMENU",text.c_str(),tone,travel?Icon::Place:heal?Icon::Health:cash?Icon::Cash:car?Icon::Car:Icon::Player,!want_);
    }
    if (pending_) {
        pending_ = false;
        std::vector<std::pair<Key, int>> keys;
        {
            std::lock_guard<std::mutex> lock(keysLock_);
            keys.swap(keys_);
        }
        for (auto& [k, vk] : keys) onKey(k, vk, t);
    }
    shared_->mapVisible = want_ && tab_ == 3;
    shared_->inventoryVisible = want_ && tab_ == 2;
    notices_.tick(t,want_,kit_.look);
    // A held key repeats.
    const int held = held_;
    if (held != heldSeen_) {
        heldSeen_ = held;
        heldAt_ = t;
        nextRepeat_ = t + 0.35;
    } else if (held != static_cast<int>(Key::Open) && isOpen_ && !capturing_ && t >= nextRepeat_) {
        nextRepeat_ = std::max(nextRepeat_ + 0.045, t - 0.1);
        onKey(static_cast<Key>(held), 0, t);
    }
}

// ---- Paint ------------------------------------------------------------------------------------------------------

void MenuScreen::paint(Gfx& g, float w, float h, double t) {
    const double dt = std::min(0.1, std::max(0.0, t - last_));
    last_ = t;
    amount_ = kit_.look.animate ? clamp01(amount_ + (want_ ? dt / 0.28 : -dt / 0.2)) : (want_ ? 1.f : 0.f);
    kit_.prepare(g, h);
    const bool hudVisible=hudOn() && snap_.inWorld && (feed().card==0 || feed().card==2);  // another Luz card (Luz 1, LuzLink 3) is open: it has the space
    hudShown_ = kit_.look.animate ? clamp01(hudShown_ + (hudVisible ? dt / 0.3 : -dt / 0.3)) : (hudVisible ? 1.f : 0.f);
    if (hudShown_ > 0 && amount_ < 1) paintHud(g, w, h, t, hudShown_ * (1 - amount_));
    if (amount_ > 0) paintCard(g, w, h, t, kit_.look.motion() ? dt : 5.0);
    notices_.paint(kit_,g,w,t,amount_);
}

void MenuScreen::bar(Gfx& g, float x, float cy, float w, float h, float v, D2D1_COLOR_F fill, D2D1_COLOR_F track) {
    g.dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, cy - h / 2, x + w, cy + h / 2), h / 2, h / 2),
                               kit_.solid(track));
    if (v > 0.003f)
        g.dc->FillRoundedRectangle(
            D2D1::RoundedRect(D2D1::RectF(x, cy - h / 2, x + std::max(h, w * clamp01(v)), cy + h / 2), h / 2, h / 2),
            kit_.solid(fill));
}

// Five stars ending at RIGHT, LIT of them lit; MARK: a fine tick after that many (the game's own), -1 none.
void MenuScreen::stars(Gfx& g, float right, float cy, int lit, float size, float alpha, bool onLight, int mark) {
    const float step = size * 1.18f;
    for (int i = 0; i < 5; i++) {
        const float x = right - (5 - i) * step + (step - size) / 2;
        const bool on = i < lit;
        D2D1_COLOR_F c = on ? withA(onLight ? accent(true) : amber(), alpha) : onLight ? ink(0.4f * alpha) : white(0.43f * alpha);
        kit_.icon(g,Icon::Star,x+size/2,cy,size,c,on);
    }
    if (mark >= 0 && mark < 5) {
        const float x = right - (5 - mark) * step - step * 0.05f, s = kit_.scale();
        g.dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x - 1.25f * s, cy - 13 * s, x + 1.25f * s, cy + 13 * s),
                                                     1.25f * s, 1.25f * s),
                                   kit_.solid(onLight ? ink(0.45f) : white(0.55f)));
    }
}

// The pin of a pinned value, its right end at RIGHT.
void MenuScreen::pinMark(Gfx& g, float right, float cy, bool hl) {
    const float s = kit_.scale();
    kit_.icon(g,Icon::Pin,right-11*s,cy,22*s,accent(hl));
}

void MenuScreen::paintStatus(Gfx& g, const Card& c) {
    const float s = c.s, right = c.x1;
    const auto f = heading(24, s);
    if (!snap_.hasNatives || !snap_.inWorld) {
        kit_.textMid(g, tr(snap_.hasNatives ? L"WAITING FOR THE GAME" : L"NO NATIVES"), f, right, c.y + 68 * s,
                     snap_.hasNatives ? amber() : toneColor(Tone::Error), 2);
        return;
    }
    const float top = c.y + 49 * s, bottom = c.y + 86 * s;
    if (tab_==4) {
        const auto& w = snap_.session;
        kit_.textMid(g,clockLabel(w.minutes),heading(28,s),right,top,white(),2);
        kit_.textMid(g,upper(tr(climates[w.weather<0?11:w.weather].name)),heading(20,s),right,bottom,rgba(kAqua),2);
        return;
    }
    if (tab_ == 3) {
        kit_.icon(g,Icon::Place,right-16*s,top,32*s,rgba(kAqua));
        kit_.textMid(g,snap_.traveling ? (lang_=="de"?L"REISE …":L"TRAVELING…") :
                         snap_.inVehicle ? tr(L"Vehicle") : tr(L"ON FOOT"),heading(22,s),right,bottom,white(),2);
        return;
    }
    if (tab_ == 2) {
        kit_.textMid(g, upper(tr(L"Inventory")), heading(22,s), right, top, muted(), 2);
        kit_.textMid(g, snap_.inventoryReady ? std::to_wstring(snap_.owned.count()) : L"–", heading(26,s), right, bottom, white(), 2);
        return;
    }
    if (tab_ == 1 && page_ != 0) {
        const auto name = snap_.vehicle ? upper(snap_.vehicleModel >= 0 ? vehicleName(snap_.vehicleModel) : tr(L"Vehicle"))
                                        : tr(L"ON FOOT");
        auto nameF = heading(22, s);
        if (kit_.size(g, name, nameF).width > 250 * s) nameF = heading(17, s);
        kit_.textMid(g, name, nameF, right, (top + bottom) * 0.5f, snap_.vehicle ? white() : muted(), 2);
        return;
    }
    const wchar_t* who = snap_.character == 1 ? L"JASON" : snap_.character == 2 ? L"LUCIA" : L"";
    kit_.textMid(g, who, f, right - 122 * s, top, white(), 2);
    bar(g, right - 106 * s, top, 106 * s, 9 * s, snap_.healthMax > 0 ? snap_.health / snap_.healthMax : 0,
        green(), white(0.19f));
    stars(g, right, bottom, snap_.wanted, 18 * s, 1, false);
    if (snap_.cashKnown) {
        const auto cash = dollars(snap_.cash, lang_ == "de");
        auto cashF = heading(24, s);
        if (kit_.size(g, cash, cashF).width > 128 * s) cashF = heading(19, s);
        kit_.textMid(g, cash, cashF, right - 122 * s, bottom, white(), 2);
    }
}

void MenuScreen::paintTabs(Gfx& g, const Card& c, double t) {
    std::vector<TabLabel> labels;
    for (const auto& tab : tabs_)
        labels.push_back({tab.icon == Icon::Settings ? L"SETUP" : upper(tr(tab.name)), tab.icon});
    kit_.tabs(g, c, labels, tab_, t);
}

void MenuScreen::paintPreview(Gfx& g, const Card& c, const Row& r, double t) {
    const float s = c.s, cy = kit_.listBottom(c) + 38 * s, x1 = c.x1;
    Font f = font(kUi, 21 * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    f.maxWidth = 332 * s;
    const bool de = lang_ == "de";
    const bool model = r.kind == Kind::Action && r.act == Act::Spawn;
    if (model) {
        const int id = r.slot;
        if (previewId_ != id) {
            previewId_ = id;
            previewAt_ = t;
        }
        const float u = kit_.look.motion() ? clamp01(float((t-previewAt_) / .18)) : 1.f;
        const float a = 1.f - (1.f-u)*(1.f-u)*(1.f-u);
        const float x = x1 - 282*s + 9*s*(1-a), y = cy - 14*s;
        auto box = [&](float l, float top, float w, float h, float radius, D2D1_COLOR_F color) {
            color.a *= a;
            g.dc->FillRoundedRectangle(D2D1::RoundedRect({x+l*s,y+top*s,x+(l+w)*s,y+(top+h)*s},
                                         radius*s,radius*s),kit_.solid(color));
        };
        box(-6,-6,288,144,14,white(.12f));
        box(-4,-4,284,140,12,ink(.98f));
        {
            const auto key = wide(vehicleAt(r.slot)->name);
            const auto dst = D2D1::RectF(x, y, x+276*s, y+132*s);
            const auto folder = dir_ + L"\\previews\\";
            if (kit_.photo(g, folder+key+L".jpg", dst, a, false) ||
                kit_.photo(g, folder+key+L".webp", dst, a, false) ||
                (key == L"coquette4" && kit_.photo(g, folder+L"park.jpg", dst, a, true))) return;
            const auto tint = kPalette[r.slot % 5];
            box(0,0,276,132,9,rgba(tint,.13f));
            kit_.icon(g,Icon::Car,x+138*s,y+49*s,87*s,rgba(tint,a));
            kit_.textMid(g, de ? L"SYMBOLANSICHT" : L"SYMBOL",heading(19,s),x+138*s,y+105*s,white(.72f*a),1);
            return;
        }
    }
    previewId_ = -1;
    switch (r.kind) {
    case Kind::Stars:
        if (r.feature >= 0 || snap_.inWorld) stars(g, x1, cy, rowValue(r, t), 28 * s, 1, false);
        break;
    case Kind::Slider: {  // the game's value beside yours
        const Range rg = rangeOf(r);
        kit_.textMid(g, tr(L"Game") + L"  " + formatValue(rg.game, rg.unit, de), f, x1, cy, muted(), 2);
        break;
    }
    case Kind::Live: {  // the game's own value now, whatever the row shows
        const int v = snap_.inWorld ? liveValue(snap_, r.live) : -1;
        if (v < 0) break;
        const Range rg = liveRange(snap_, r.live);
        const float bw = 150 * s;
        bar(g, x1 - bw, cy, bw, 8 * s, static_cast<float>(v - rg.lo) / std::max(1, rg.hi - rg.lo), rgba(kPink), white(0.16f));
        kit_.textMid(g, tr(L"Game") + L"  " + valueText(r, v), f, x1 - bw - 16 * s, cy, muted(), 2);
        break;
    }
    case Kind::Action:
        if (!snap_.inWorld) break;
        if (r.act == Act::Heal && snap_.healthMax > 0) {
            const float bw = 90 * s;
            bar(g, x1 - bw, cy, bw, 8 * s, 1, green(), white(0.16f));
            kit_.textMid(g, L"→", f, x1 - bw - 14 * s, cy, white(0.6f), 2);
            bar(g, x1 - 2 * bw - 44 * s, cy, bw, 8 * s, snap_.health / snap_.healthMax, rgba(kPink), white(0.16f));
        } else if (r.act == Act::AddCash && snap_.cashKnown) {
            const long long before = cashAfter_ >= 0 ? cashBefore_ : snap_.cash;
            const long long after = cashAfter_ >= 0 ? cashAfter_ : snap_.cash + 250000;
            kit_.textMid(g, dollars(before, de) + L"  →  " + dollars(after, de), f, x1, cy, white(0.8f), 2);
        }
        break;
    default: break;
    }
}

void MenuScreen::paintCard(Gfx& g, float w, float h, double t, double dt) {
    ID2D1Bitmap1* horizons[5]{};
    if (page_==7) for (int j=0;j<5;++j) horizons[j]=kit_.miniature(g,static_cast<Sky>(j));
    const Card c = kit_.beginCard(g, w, h, amount_, t - openedAt_, tr(L"MENU"));
    const float s = c.s, x0 = c.x0, x1 = c.x1;
    paintStatus(g, c);

    kit_.beginPage(g, c, t - pageAt_, pageDir_);
    if (page_ >= 0) kit_.backTitle(g, c, upper(tr(pages_[page_].name)), upper(tr(tabs_[tab_].name)));
    else paintTabs(g, c, t);

    auto& rs = rows();
    const float top = kit_.listTop(c), bottom = kit_.listBottom(c), view = bottom - top;
    float px = 0, py = 0;
    const bool pressed = [&] {
        // Hit-test only a fresh press on a visible cursor in this game's client area.
        const bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        const bool click = down && !mouseHeld_;
        mouseHeld_ = down;
        if (!click || capturing_ || !want_ || typing_ || amount_ < 1 || t - pageAt_ < 0.15) return false;
        HWND window = GetForegroundWindow();
        DWORD pid = 0;
        GetWindowThreadProcessId(window, &pid);
        CURSORINFO cursor{};
        cursor.cbSize = sizeof(cursor);
        RECT client{};
        if (pid != GetCurrentProcessId() || !GetCursorInfo(&cursor) || !(cursor.flags & CURSOR_SHOWING) ||
            !ScreenToClient(window, &cursor.ptScreenPos) || !GetClientRect(window, &client) ||
            client.right <= 0 || client.bottom <= 0) return false;
        px = cursor.ptScreenPos.x * w / client.right;
        py = cursor.ptScreenPos.y * h / client.bottom;
        return true;
    }();
    if (page_ == 4 || page_ == 7 || page_ == 8) {
        const bool inv = tab_ == 2, de = lang_ == "de";
        const bool scene = page_==7, sky = page_==8;
        const auto& state = snap_.session;
        const int active = scene ? state.scene : sky ? (state.weather<0?11:state.weather) : inv ? inventoryFilter_ : spawnGroup_;
        const float gap = 12*s, width = (x1-x0-2*gap)/3;
        const int lines = (int(rs.size())+2)/3;
        const float height = (view-gap*(lines+1))/lines;
        int hit = -1;
        for (int i=0; i<int(rs.size()); ++i) {
            const float x = x0+(i%3)*(width+gap), y = top+gap+(i/3)*(height+gap);
            const auto tile = D2D1::RoundedRect({x,y,x+width,y+height}, 14*s,14*s);
            const bool focus = i == sel_;
            const bool special = inv && i < 3;
            const auto tint = special ? rgba(kPalette[i]) : rgba(kPink);
            g.dc->FillRoundedRectangle(tile, kit_.solid(focus ? rgba(255,230,241) :
                special ? withA(tint,.17f) : white(.075f)));
            g.dc->DrawRoundedRectangle(tile,kit_.solid(i == active ? tint : white(.15f)),(i==active?2.f:1.f)*s);
            const auto fg = focus ? ink() : white();
            const float cx = x+width/2;
            if (scene) {
                const int idx = static_cast<int>(skyAt(scenes[i].minutes/60));
                constexpr unsigned colors[] = {0xD47999,0x208CB2,0xC65379,0x6A4389,0x302962};
                const auto band = D2D1::RectF(x+6*s,y+8*s,x+width-6*s,y+height*.48f);
                g.dc->FillRectangle(band,kit_.solid(D2D1::ColorF(colors[idx])));
                if (horizons[idx]) g.dc->DrawBitmap(horizons[idx],band,1.f,D2D1_INTERPOLATION_MODE_LINEAR,
                    D2D1::RectF(153,0,315,79));
                if (scenes[i].weather==6 || scenes[i].weather==9) {
                    const bool storm=scenes[i].weather==9;
                    g.dc->FillRectangle(band,kit_.solid(rgba(18,30,63,storm?.48f:.28f)));
                    const float phase=kit_.look.motion()?float(std::fmod(t,10.0)):0.f;
                    for (int drop=0;drop<(storm?34:18);++drop) {
                        float dx=band.left+(18+(drop*47)%180)*s;
                        float dy=band.top+(3+std::fmod(drop*29.f+phase*160,96.f))*s;
                        g.dc->DrawLine({dx,dy},{dx-(storm?8:3)*s,dy+9*s},kit_.solid(white(.45f)),1.6f*s);
                    }
                }
                const float shimmer = kit_.look.motion() ? .5f+.45f*float(std::sin(t*2+i)) : .65f;
                g.dc->DrawLine({cx-12*s,band.bottom-5*s},{cx+10*s,band.bottom-5*s},kit_.solid(white(shimmer)),2*s);
            }
            auto label = scene || sky ? tr(rs[i].label) : rs[i].label;
            auto f = font(kUi,24*s,DWRITE_FONT_WEIGHT_SEMI_BOLD);
            if (kit_.size(g,label,f).width > width-14*s) f = font(kUi,21*s);
            const auto split = rs[i].label.find(L" & ");
            const bool twoLines = split != std::wstring::npos && kit_.size(g,rs[i].label,f).width > width-14*s;
            f.maxWidth = width-10*s;
            if (twoLines) {
                kit_.textMid(g,rs[i].label.substr(0,split),f,cx,y+height*.25f,fg,1);
                kit_.textMid(g,rs[i].label.substr(split+1),f,cx,y+height*.46f,fg,1);
            } else kit_.textMid(g,label,f,cx,y+height*(scene?.64f:.36f),fg,1);
            if (scene || sky) {
                if (scene) kit_.textMid(g,clockLabel(scenes[i].minutes),font(kUi,22*s),cx,y+height*.84f,focus?ink():rgba(kAqua),1);
                else {
                    const float mid=y+height*.72f;
                    auto* pen=kit_.solid(focus?ink():i<3?amber():rgba(kAqua));
                    auto stroke=[&](float a,float b,float u,float v) {
                        g.dc->DrawLine({cx+a*s,mid+b*s},{cx+u*s,mid+v*s},pen,2.4f*s);
                    };
                    if (i<3) {
                        g.dc->DrawEllipse(D2D1::Ellipse({cx,mid},8*s,8*s),pen,2*s);
                        if (i!=1) for (int j=0;j<8;++j) {
                            float u=std::cos(j*.7854f),v=std::sin(j*.7854f);
                            stroke(u*11,v*11,u*16,v*16);
                        }
                        if (i==2) stroke(-4,0,4,0);
                    } else if (i==4 || i==5) {
                        for (float j=-1;j<=(i==4?1.f:2.f);++j) stroke(-13+j*3,j*6,13+j*3,j*6);
                    } else if (i==6 || i==9) {
                        for (float j=-1;j<=1;++j) stroke(j*10,-10,j*10-(i==6?6.f:13.f),10);
                    } else if (i==7 || i==8) {
                        stroke(5,-16,-8,1); stroke(-8,1,6,1); stroke(6,1,-5,16);
                        if (i==7) stroke(-16,-11,0,-11);
                    } else if (i==10) {
                        g.dc->DrawEllipse(D2D1::Ellipse({cx,mid},9*s,9*s),pen,3*s);
                        stroke(7,-6,-6,-15); stroke(-7,6,6,15);
                    } else kit_.icon(g,i==11?Icon::Undo:Icon::Weather,cx,mid,31*s,focus?ink():rgba(kAqua));
                }
                if (i==active) kit_.icon(g,Icon::Check,x+width-24*s,y+height*.72f,23*s,focus?ink():green());
                if (pressed && px>=x && px<x+width && py>=y && py<y+height) hit=i;
                continue;
            }
            int n = 0;
            if (!inv) n = int(vehicleCatalog()[i].models.size());
            else if (i==0) n = int(snap_.owned.count());
            else if (i==1) n = int(starred_.count());
            else if (i==2) n = int(catalogEntries().size());
            else n = kWeapons[i-3].count;
            auto count = inv && i==0 && !snap_.inventoryReady ? std::wstring(L"–") : std::to_wstring(n);
            kit_.textMid(g,count,font(kUi,21*s),cx,y+height*.72f,focus?ink(.75f):muted(),1);
            if (i==active) kit_.icon(g,Icon::Check,x+width-24*s,y+height*.72f,23*s,focus?ink():green());
            if (pressed && px>=x && px<x+width && py>=y && py<y+height) hit=i;
        }
        if (scene || sky) {
            const auto line = scene ? clockLabel(scenes[sel_].minutes)+L"   ·   "+tr(climates[scenes[sel_].weather].name)+
                L"   ·   "+tr(L"Traffic")+L" "+std::to_wstring(scenes[sel_].traffic)+L" %" :
                sel_==11 ? (de?L"Natürlichen Wetterverlauf wiederherstellen.":L"Restore the weather cycle.") :
                state.hold ? tr(L"Hold weather") : !state.fade ? tr(L"Instant") : tr(L"Transition")+L" "+std::to_wstring(fadeSeconds[state.fade])+L" s";
            kit_.detail(g,c,upper(tr(rs[sel_].label)),line,de?L"Mit 5 anwenden. Mit 0 zurück.":L"5 to apply. 0 to return.",status_,statusTone_,0);
        } else kit_.detail(g,c,upper(rs[sel_].label),tr(L"Select to apply. Back keeps your previous choice."),
                    de ? L"Mit 8 und 2 die Zeile wechseln. Mit 4 und 6 seitwärts." :
                         L"Use 8 and 2 for rows, 4 and 6 for columns.",L"",Tone::Info,0);
        kit_.endPage(g);
        kit_.footer(g,c,{{tr(L"SELECT"),L"5"},{tr(L"BACK"),L"0"}},L"LuzMenu",t);
        kit_.endCard(g);
        if (hit>=0) { sel_=hit; select(rs[hit],t); }
        return;
    }
    std::vector<float> ys;
    float total = 0;
    for (const Row& r : rs) {
        ys.push_back(total);
        total += (r.kind == Kind::Header ? kHeadRowH : kSetRowH) * s;
    }
    auto rh = [&](size_t i) { return (rs[i].kind == Kind::Header ? kHeadRowH : kSetRowH) * s; };
    const int sel = sel_ >= 0 && sel_ < static_cast<int>(rs.size()) && selectable(rs[sel_]) ? sel_ : -1;
    if (sel >= 0) {
        const float above = sel > 0 && rs[sel - 1].kind == Kind::Header ? rh(sel - 1) : 0;
        kit_.scrollTo(list_, ys[sel], rh(sel), above, total, view, dt);
    } else {
        kit_.scrollTo(list_, -1, 0, 0, total, view, dt);
    }
    const float scroll = list_.scroll;
    kit_.beginList(g, c, list_, sel >= 0 ? top + ys[sel] - scroll : 0, sel >= 0 ? rh(sel) : 0, dt);
    auto onLightAt = [&](float y, float h2) { return kit_.onLight(list_, sel >= 0, y, h2); };

    const Font labelF = font(kUi, 27 * s, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 0, 342 * s);
    const Font valueF = font(kUi, 25 * s);
    const bool stale = !snap_.inWorld;
    for (size_t i = 0; i < rs.size(); i++) {
        Row& r = rs[i];
        const float y = top + ys[i] - scroll, h2 = rh(i), cy = y + h2 / 2;
        if (y > bottom || y + h2 < top) continue;
        if (r.kind == Kind::Header) {
            kit_.section(g, c, upper(tr(r.label)), y + h2 - 25 * s);
            continue;
        }
        const bool hl = onLightAt(y, h2), chosen = static_cast<int>(i) == sel;
        const D2D1_COLOR_F fg = hl ? ink() : white(), dim = hl ? ink(0.7f) : muted();
        const bool on = rowActive(r), noted = !r.note.empty() && (r.kind == Kind::Action || !shared_->want[kGod]);
        // Markers: pink while it acts, amber where it acts with a side effect (an action's: always).
        if (on && noted)
            g.dc->FillEllipse(D2D1::Ellipse({x0 - 17 * s, cy}, 4.5f * s, 4.5f * s), kit_.solid(amber(0.95f)));
        else if (on)
            g.dc->FillEllipse(D2D1::Ellipse({x0 - 17 * s, cy}, 4.5f * s, 4.5f * s), kit_.solid(rgba(kPink)));
        else if (r.kind == Kind::Action && noted)
            g.dc->FillEllipse(D2D1::Ellipse({x0 - 17 * s, cy}, 3.5f * s, 3.5f * s), kit_.solid(amber(0.9f)));
        float labelX = x0 + 4 * s;
        if (tab_==3) {
            kit_.icon(g,r.kind==Kind::Page ? Icon::World : r.kind==Kind::Action && r.act==Act::ReturnTrip ?
                      Icon::Undo : Icon::Place,x0+16*s,cy,26*s,hl ? ink() : rgba(kAqua));
            labelX += 43*s;
        }
        if (tab_==4) {
            const Icon symbol = r.kind==Kind::Page ? (r.page==7?Icon::World:Icon::Weather) :
                r.slot==Traffic || r.slot==Parked ? Icon::Car : r.slot==Crowds ? Icon::Player :
                r.slot==ResetWorld ? Icon::Undo : r.slot==FreezeWeather || r.slot==Fade ? Icon::Weather : Icon::Clock;
            kit_.icon(g,symbol,x0+16*s,cy,27*s,hl?ink():on?green():rgba(kAqua));
            labelX+=43*s;
        }
        if (r.setting.starts_with("hud.")) {
            const Icon icon = r.setting == "hud.coords" ? Icon::Place : r.setting == "hud.fps" ? Icon::Hud :
                              r.setting == "hud.wanted" ? Icon::Star : r.setting == "hud.pins" ? Icon::Pin :
                              r.setting == "hud.vitals" ? Icon::Health : r.setting == "hud.speed" ||
                              r.setting == "hud.vehiclesOnly" ? Icon::Car : Icon::Settings;
            kit_.icon(g, icon, x0 + 16 * s, cy, 27 * s, hl ? ink() : rowValue(r,t) ? green() : muted());
            labelX += 43 * s;
        }
        auto rowFont = labelF;
        if (tab_==3) rowFont.maxWidth = 406*s;
        kit_.textMid(g, tr(r.label), rowFont, labelX, cy, fg);
        const bool typingHere = typing_ && chosen;
        const bool pinned = r.live >= 0 && shared_->pinned[r.live] != kUnpinned;
        switch (r.kind) {
        case Kind::Toggle: {
            const int v = rowValue(r, t);
            r.knob = approach(r.knob, v ? 1.f : 0.f, dt, 18);
            kit_.toggle(g, x1, cy, r.knob, hl);
            kit_.textMid(g, tr(v ? L"On" : L"Off"), valueF, x1 - 64 * s - 18 * s, cy, dim, 2);
            break;
        }
        case Kind::Choice: {
            const int n = static_cast<int>(r.options.size()), v = std::clamp(rowValue(r, t), 0, n - 1);
            kit_.choice(g, x1, cy, fg, dim, std::to_wstring(v + 1) + L" / " + std::to_wstring(n), tr(r.options[v]));
            break;
        }
        case Kind::Slider:
        case Kind::Live: {
            const Range rg = rangeOf(r);
            const int v = stale && r.live >= 0 ? -1 : rowValue(r, t);
            const float span = static_cast<float>(std::max(1, rg.hi - rg.lo));
            r.shown = approach(r.shown, v < 0 ? 0.f : clamp01((v - rg.lo) / span), dt, 20);
            const float mark = r.feature >= 0 ? clamp01((rg.game - rg.lo) / span) : -1.f;
            const std::wstring label = typingHere ? typed_ + L"|" : valueText(r, v);
            const float tl = kit_.slider(g, x1, cy, r.shown, hl, label, typingHere ? accent(hl) : fg, mark);
            if (pinned) pinMark(g, tl - 14 * s, cy, hl);
            break;
        }
        case Kind::Stars: {
            const int v = stale && r.live >= 0 ? 0 : rowValue(r, t);
            const float size = 26 * s;
            if (typingHere) {
                kit_.textMid(g, typed_ + L"|", valueF, x1, cy, accent(hl), 2);
            } else {
                stars(g, x1, cy, std::max(0, v), size, 1, hl, r.feature >= 0 ? kFeatureRange[r.feature].game : -1);
                if (pinned) pinMark(g, x1 - 5 * size * 1.18f - 12 * s, cy, hl);
            }
            break;
        }
        case Kind::Value:
            kit_.textMid(g, snap_.cashKnown ? dollars(snap_.cash, lang_ == "de") : L"–", valueF, x1, cy, fg, 2);
            break;
        case Kind::KeyBind: {
            const bool hot = capturing_ && chosen;
            const std::wstring label = hot ? tr(L"PRESS A KEY") : wide(vkLabel(openVk_));
            kit_.chip(g, label, x1, cy, hot ? kChipWaiting : hl ? kChipLight : kChipCard, t);
            break;
        }
        case Kind::Control: {
            const auto& state = snap_.session;
            std::wstring value;
            switch (r.slot) {
            case DayPart: value=clockLabel(state.minutes); break;
            case Hour: value=clockLabel(state.minutes).substr(0,2); break;
            case Minute: value=state.minutes<0?L"–":clockLabel(state.minutes).substr(3); break;
            case Pace: value=std::to_wstring(pacePercent[state.pace])+L" %"; break;
            case Fade: value=state.hold || !state.fade ? tr(L"Instant") : std::to_wstring(fadeSeconds[state.fade])+L" s"; break;
            case Traffic: case Parked: case Crowds:
                value=std::to_wstring(r.slot==Traffic ? state.traffic : r.slot==Parked ? state.parked : state.crowds)+L" %"; break;
            case FreezeTime: case FreezeWeather: case Hazards: case Cabin:
                r.knob=approach(r.knob,on?1.f:0.f,dt,18);
                kit_.toggle(g,x1,cy,r.knob,hl);
                kit_.textMid(g,tr(on?L"On":L"Off"),valueF,x1-82*s,cy,dim,2);
                continue;
            }
            if (r.slot<=Fade) kit_.choice(g,x1,cy,fg,dim,L"",value);
            else if (!value.empty()) kit_.textMid(g,value,valueF,x1,cy,on&&!hl?green():dim,2);
            else kit_.icon(g,r.slot==ResetWorld?Icon::Undo:tab_==0?Icon::Player:Icon::Car,x1-12*s,cy,24*s,dim);
            break;
        }
        case Kind::Page:
            if (r.page==7 || r.page==8) {
                const auto& state=snap_.session;
                auto label = r.page==7 ? (state.scene<0 ? std::wstring(L"9") : std::wstring(scenes[state.scene].name)) :
                             tr(climates[state.weather<0?11:state.weather].name);
                kit_.textMid(g,label,valueF,x1-42*s,cy,fg,2);
            }
            if ((r.page == 0 && !vitalsKnown()) || ((r.page == 1 || r.page == 2 || r.page == 6) && !snap_.vehicle))
                kit_.textMid(g, tr(L"not active"), valueF, x1, cy, dim, 2);
            else kit_.chevron(g, x1 - 10 * s, cy, dim);
            break;
        case Kind::Filter: {
            const auto name = filterName(inventoryFilter_);
            kit_.textMid(g, name, valueF, x1-42*s, cy, fg, 2);
            kit_.chevron(g, x1-10*s, cy, dim);
            break;
        }
        case Kind::Inventory:
            if (starred_[r.slot]) kit_.icon(g,Icon::Star,x1-32*s,cy,26*s,hl ? ink() : amber(),true);
            if (snap_.inventoryReady && snap_.owned[r.slot])
                kit_.icon(g,Icon::Check,x1-76*s,cy,24*s,hl ? ink() : green());
            break;
        case Kind::More:
            kit_.textMid(g, std::to_wstring(i - 2) + L" / " + std::to_wstring(vehicleCatalog()[spawnGroup_].models.size()),
                         valueF, x1 - 42 * s, cy, dim, 2);
            kit_.chevron(g, x1 - 10 * s, cy, dim);
            break;
        case Kind::Catalog: break; // Drawn in the category grid.
        case Kind::Pick: {
            const int v = pickValue(r), n = pickCount(r);
            if (typingHere) kit_.textMid(g, typed_ + L"|", valueF, x1, cy, accent(hl), 2);
            else if (r.pick == Pick::Group) {
                Font nameF = valueF;
                nameF.maxWidth = 390 * s;
                kit_.textMid(g, pickName(r, v), nameF, x1 - 130 * s, cy, fg, 2);
                kit_.textMid(g, std::to_wstring(v + 1) + L" / " + std::to_wstring(n),
                             font(kUi, 22 * s), x1 - 34 * s, cy, dim, 2);
                kit_.chevron(g, x1 - 10 * s, cy, dim);
            }
            else kit_.choice(g, x1, cy, fg, dim, v < 0 ? L"– / " + std::to_wstring(n) : std::to_wstring(v + 1) + L" / " + std::to_wstring(n),
                             pickName(r, v));
            break;
        }
        case Kind::Destination:
        case Kind::Action: {
            if (r.act==Act::Engine && snap_.session.running>=0)
                kit_.textMid(g,tr(snap_.session.running?L"On":L"Off"),valueF,x1-42*s,cy,dim,2);
            if (tab_==3) {
                const auto point = destination(r);
                std::wstring info = L"–";
                if (point.valid() && snap_.posKnown) {
                    const float distance = std::hypot(point.x-snap_.x,point.y-snap_.y);
                    wchar_t buf[48]{};
                    if (distance>=1000) swprintf_s(buf,L"%.1f km",distance/1000.f);
                    else swprintf_s(buf,L"%.0f m",distance);
                    info = buf;
                    if (lang_=="de") std::replace(info.begin(),info.end(),L'.',L',');
                } else if (r.kind==Kind::Destination && r.slot<5 && !point.valid())
                    info = lang_=="de" ? L"+ Speichern" : L"+ Save";
                kit_.textMid(g,info,valueF,x1,cy,point.valid()?fg:dim,2);
                break;
            }
            const Icon icon = r.act == Act::Heal ? Icon::Health : r.act == Act::AddCash ? Icon::Cash
                            : r.act == Act::Repair ? Icon::Check : vehicleRow(r) || r.act == Act::Spawn || r.act == Act::EnterNearest ? Icon::Car
                            : Icon::Play;
            kit_.icon(g, icon, x1 - 12 * s, cy, 24 * s, vehicleRow(r) && !snap_.vehicle ? white(0.3f) : dim);
            break;
        }
        case Kind::Reset: kit_.icon(g,Icon::Undo,x1-12*s,cy,24*s,dim); break;
        default: break;
        }
        if (i + 1 < rs.size() && rs[i + 1].kind != Kind::Header && !hl && !onLightAt(y + h2, h2))
            kit_.separator(g, x0, x1, y + h2);
    }
    kit_.endList(g, c, list_, total);

    // What the chosen row does.
    std::wstring title, meta, body, status = status_;
    Tone tone = statusTone_;
    const Row* chosen = sel >= 0 ? &rs[sel] : nullptr;
    if (chosen) {
        const Row& r = *chosen;
        title = upper(tr(r.label));
        if (r.feature >= 0) meta = L"settings\\LuzMenu.ini  ·  " + wide(featureSection(r.feature)) + wide(kFeatureKeys[r.feature]);
        else if (r.live >= 0) meta = tr(L"Live from the game") + L"  ·  pin." + wide(kLiveKeys[r.live]);
        else if (!r.setting.empty()) meta = L"settings\\LuzMenu.ini  ·  " + wide(r.setting);
        else if (r.kind == Kind::Value) meta = tr(L"Live from the game");
        else if (r.kind==Kind::Control || tab_==4) meta = tab_==4 ? clockLabel(snap_.session.minutes)+L"   ·   "+
                tr(climates[snap_.session.weather<0?11:snap_.session.weather].name) : tr(L"Action");
        else if (r.kind == Kind::Action || r.kind == Kind::Reset) meta = tr(L"Action");
        else if (r.kind == Kind::Pick && (r.pick == Pick::Look || r.pick == Pick::Part))
            meta = (r.pick == Pick::Look ? wide(kLooks[r.slot].title) : wide(kPerf[r.slot].title)) + L"  ·  " +
                   std::to_wstring(pickCount(r));
        body = tr(r.help);
        if (r.kind == Kind::Filter || r.kind == Kind::Inventory) {
            const bool de = lang_ == "de";
            if (!snap_.inWorld) meta = de ? L"Keine Spielfigur aktiv" : L"No active player";
            else if (!snap_.inventoryAvailable) meta = de ? L"Inventar nicht verfügbar" : L"Inventory unavailable";
            else if (!snap_.inventoryReady) meta = de ? L"Inventar wird geladen …" : L"Reading inventory…";
            else if (r.kind == Kind::Inventory)
                meta = snap_.owned[r.slot] ? tr(L"Owned") : (de ? L"Nicht im Besitz" : L"Not owned");
            else meta = std::to_wstring(snap_.owned.count()) + (de ? L" im Besitz" : L" owned");
            if (rs.size() == 2 && inventoryFilter_ == 1) body = de ? L"Keine Favoriten. Mit 6 zum Katalog." : L"No favorites. Press 6 for the catalog.";
        }
        if (tab_ == 3) {
            const auto point = destination(r);
            if (point.valid()) {
                wchar_t buf[100]{};
                swprintf_s(buf,L"X  %.1f     Y  %.1f     Z  %.1f",point.x,point.y,point.z);
                meta = buf;
                if (lang_=="de") std::replace(meta.begin(),meta.end(),L'.',L',');
            } else if (r.kind==Kind::Destination) body = tr(L"Save here with 5.");
            else if (r.kind==Kind::Action) meta = tr(r.act==Act::Waypoint ? L"Set a waypoint first" : L"No destination");
            if (snap_.traveling) status = lang_=="de" ? L"Zielgebiet wird geladen …" : L"Loading destination…";
        }
        const bool game = tab_ <= 1 || tab_==3 || tab_==4;
        if (capturing_) {
            status = tr(L"Press the key to use. Esc keeps the one it has.");
            tone = Tone::Info;
        } else if (typing_) {
            status = tr(L"Type the value, 5 or Enter takes it, Esc drops it.");
            tone = Tone::Info;
        } else if (status.empty() && game && !snap_.hasNatives) {
            status = tr(L"This LuzHook gives LuzMenu no natives");
            tone = Tone::Error;
        } else if (status.empty() && game && !snap_.inWorld) {
            status = tr(L"Waits until you are in the game");
            tone = Tone::Info;
        } else if (status.empty() && vehicleRow(r) && !snap_.vehicle) {
            status = tr(L"Acts on the vehicle you are in");
            tone = Tone::Info;
        } else if (status.empty() && r.live == kCash && !snap_.hasCashSet) {
            status = tr(L"This LuzHook can't set cash");
            tone = Tone::Warning;
        } else if (status.empty() && r.live >= 0 && shared_->pinned[r.live] != kUnpinned) {
            status = tr(L"Pinned: the game can't change it");
            tone = Tone::Pin;
        } else if (status.empty() && r.live == kStamina && snap_.staminaMax <= 0) {
            status = tr(L"The game gives no stamina to read; 5 still pins it full");
            tone = Tone::Info;
        } else if (status.empty() && !r.note.empty() && rowActive(r) && !shared_->want[kGod]) {
            status = tr(r.note);
            tone = Tone::Warning;
        } else if (status.empty() && !r.note.empty() && r.kind == Kind::Action) {
            status = tr(r.note);
            tone = Tone::Warning;
        }
    }
    const bool preview = chosen && (chosen->kind == Kind::Slider || chosen->kind == Kind::Live ||
                                    chosen->kind == Kind::Stars || chosen->kind == Kind::Action);
    kit_.detail(g, c, title, meta, body, status, tone, preview ? 348 * s : 0);
    if (chosen) paintPreview(g, c, *chosen, t);

    kit_.endPage(g);

    std::vector<Hint> hints;
    const std::wstring openKey = wide(vkLabel(openVk_));
    if (capturing_) {
        hints.push_back({tr(L"KEEP"), L"ESC"});
    } else if (typing_) {
        hints.push_back({tr(L"TAKE"), L"5"});
        hints.push_back({tr(L"DROP"), L"ESC"});
    } else if (chosen) {
        const Row& r = *chosen;
        const bool pinned = r.live >= 0 && shared_->pinned[r.live] != kUnpinned;
        switch (r.kind) {
        case Kind::Toggle: hints.push_back({tr(L"SWITCH"), L"5"}); break;
        case Kind::Inventory: hints.push_back({tr(L"FAVORITE"), L"5"}); break;
        case Kind::Filter:
            hints.push_back({tr(L"LIST"), L"5"});
            hints.push_back({tr(L"CHANGE"), L"4  6"});
            break;
        case Kind::Control:
            if (r.slot<=Fade) hints.push_back({tr(L"CHANGE"),L"4  6"});
            else hints.push_back({tr(L"DO"),L"5"});
            break;
        case Kind::More:
        case Kind::Catalog: hints.push_back({tr(L"SELECT"), L"5"}); break;
        case Kind::Choice:
        case Kind::Pick:
            hints.push_back({tr(L"CHANGE"), L"4  6"});
            if (r.kind == Kind::Pick && (r.pick == Pick::Group))
                hints.push_back({tr(L"LIST"), L"5"});
            break;
        case Kind::Slider: hints.push_back({tr(L"CHANGE"), L"4  6"}); hints.push_back({tr(L"GAME"), L"DEL"}); break;
        case Kind::Stars:
        case Kind::Live:
            if (r.feature >= 0) {
                hints.push_back({tr(L"CHANGE"), L"4  6"});
                hints.push_back({tr(L"GAME"), L"DEL"});
            } else {
                if (r.settable) hints.push_back({tr(L"CHANGE"), L"4  6"});
                hints.push_back({tr(pinned ? L"UNPIN" : L"PIN"), L"5"});
            }
            break;
        case Kind::Destination:
            hints.push_back({tr(destination(r).valid()?L"TRAVEL":L"SAVE"),L"5"});
            if (r.slot<5 && destination(r).valid()) hints.push_back({tr(L"CLEAR"),L"DEL"});
            break;
        case Kind::Action:
            hints.push_back({tr(tab_==3 ? L"TRAVEL" : r.act == Act::Spawn ? L"SPAWN" : L"DO"), L"5"});
            break;
        case Kind::Reset: hints.push_back({tr(L"DO"), L"5"}); break;
        case Kind::Page:
            if ((r.page != 0 || vitalsKnown()) && ((r.page != 1 && r.page != 2 && r.page != 6) || snap_.vehicle))
                hints.push_back({tr(L"OPEN"), L"5"});
            break;
        case Kind::KeyBind: hints.push_back({tr(L"CHANGE"), L"5"}); break;
        default: break;
        }
    }
    if (!capturing_ && !typing_) {
        if (chosen && chosen->kind == Kind::Inventory) hints.push_back({tr(L"View"), L"0"});
        else if (page_ >= 0) hints.push_back({tr(L"BACK"), L"0"});
        else hints.push_back({tr(L"CLOSE"), openKey});
    }
    std::wstring always = hostName_ + (hostVersion_.empty() ? L"" : L" " + hostVersion_);
    always += L"  ·  LuzMenu " + std::wstring(kVersion);
    kit_.footer(g, c, hints, always, t);

    kit_.endCard(g);

    if (!pressed) return;
    if (page_ < 0) {
        const int index = kit_.tabAt(px, py);
        if (index >= 0) {
            if (index != tab_) switchTab(index, t);
            else if (tab_ == 2) select(rs[1], t);
            return;
        }
    }

    if (px < x0 || px > x1 || py < top || py >= bottom) return;
    for (size_t i = 0; i < rs.size(); ++i) {
        const float y = top + ys[i] - scroll;
        if (py >= y && py < y + rh(i) && selectable(rs[i])) {
            const auto& hit = rs[i];
            if (page_!=3 && tab_!=2 && tab_!=3 && tab_!=4 && hit.kind!=Kind::Control &&
                !(hit.kind==Kind::Page && (hit.page==5 || hit.page==6))) return;
            sel_ = static_cast<int>(i);
            if (hit.kind==Kind::Control && hit.slot<=Fade) {
                if (px>=x1-65*s) change(rs[i],px<x1-22*s?-1:1,t);
            }
            else select(rs[i], t);
            return;
        }
    }
}

}  // namespace luz::menu
