# State

## Neues (Session 2, 2026-12-12)
- Alle Natives haben Namen: `data/natives-names-1794606036.json` (Merged aus rage.tools, VISE, NotHGM;
  10.387 Namen für 6.829 Natives). Konsole, trace und natives.h akzeptieren jeden Namen, den ein Native trägt.
  Findings F0001-F0008 behalten ihre "current"-Namen; research_check.py akzeptiert jeden Namen eines Natives.
- Neue Dev-Mode-Werkzeuge (docs/dev-mode.md, "Native console"): `flow` (status/active/finished/node/post/guid/
  pass/arm/jump/ctl/stop/start), `snap`/`diff`, `saves backup/restore`, `trace` (count/find), `test`/`expect`/
  `press`, `cash`, `spawn`, `overlayshot`, `pin`/`unpin`, `tasktypes`.
- **Prioritäten geändert: A ist jetzt LuzLinks zweiter Lead** (live-tests.md §2 "Offene Forschung", zweiter
  Punkt; duo.md §2/§4): eine **eigene sichtbare Jason-Figur** statt der des Spiels — warum ist ein gespawnter
  Lead unsichtbar (T07, T29: Alpha 0, kein Körper, nur Namensschild), und wie bekommt ein gespawntes Ped das
  PERSCHAR-Outfit? Kandidaten: `VI_REQUEST_PED_OUTFIT_ASYNC` (0x0D705C30D6E46F42), `_SET_PERSCHAR_OUTFIT`
  (0x12E2F421D207632D), die beiden "managed object"-Zellen von `VI_CREATE_PED_ASYNC` (0x84FAC91ED5FE7B56),
  `REQUEST_META_PED_COMPONENT` (0x79066333149CF13C), `_GET_ACTIVE_PERSCHAR_OUTFIT_HASH`
  (0x191BF9A5317725A0, trägt 0x9D26590D) und `_GET_HANDLE_OF_PERSCHAR_OUTFIT` (0x0E21C2761D0FB0EB, Griff 0x10012).
  Für M2 nötig, für M1 nicht.

### Schon im Spiel versucht (2026-12-12, luzlink live-tests.md §3 + duo.md §2b/2c/2e) — NICHT erneut vorschlagen
- T01: Modell-Keys: Lucia 0x6B13B6B43F959856, Jason 0xFBF1DAE41545B75D.
- T02: VI_GET_SECONDARY_PLAYER_PED gibt immer die zweite Hauptfigur (gleicher Handle); geparkt bei (4000,4000,2500).
- T03/T03b: SET_ENTITY_COORDS an der zweiten Hauptfigur wirkt, aber die KI läuft sie zurück (Begleiter-Verhalten).
- T03c: kein TASK_-Native beim Folgen; es ist Engine-Verhalten.
- T05: Headings sind Radiant. T06: Alt-Tab pausiert nicht, das Pausemenü schon.
- T07: gespawnter Jason (`spawn ped`) ist unsichtbar: nur Namensschild, kein Körper.
- T07b: Geist mit dem echten Jason des Spiels funktioniert (F9).
- T17: F9 aus lässt die Puppe stehen, wo sie ist.
- T18/T18b/T18c: geparkter Jason: SET_ENTITY_VISIBLE (einmal oder jeden Frame) und SET_ENTITY_COLLISION wirken
  nicht; IS_ENTITY_VISIBLE bleibt 0.
- T25: _GET_PERSCHAR_INDEX_FROM_PED_INDEX gibt einen eigenen Index; _FORCE_SPAWN_PERSCHAR darauf gibt dieselbe
  Hülle zurück, weiter unsichtbar.
- T25b-f: _FORCE_DESPAWN_PERSCHAR löscht die Hülle, das System legt sofort eine neue bei (4000,4000,2500) an;
  System-Namen PLAYER_JASON / PLAYER_LUCIA; _GET_PERSCHAR_OUTFIT ist bei beiden 0; _RESET_PERSCHAR_SCHEDULE +
  Force-Spawn: weiter geparkt.
- T26: beim Laden legt die Story beide an: _CREATE_PERSISTENT_CHARACTER, _SET_PERSCHAR_SCHEDULE (Figur, 0),
  _FORCE_SPAWN_PERSCHAR (Thread 152); ein Anruf per Handy wiederholt Plan 0 + Spawn.
- T27: unser Rezept (Plan 0, Despawn, Spawn im selben Frame) gibt einen sichtbaren Jason an seinem Plan-Ort —
  nur solange die Story ihn in der Welt haben will.
- T28: hält die Story ihn fern, gibt dasselbe Rezept wieder nur eine Hülle.
- T29: `spawn ped` für beide Leads: unsichtbar, Alpha 0; SET_ENTITY_VISIBLE + Alpha 255 wirken (anders als bei
  der Hülle).
- T30: geparkt = PERSCHAR-Eintrag am Plan-Ort, _IS_PERSISTENT_CHARACTER_ENTITY_READY false, Plan aktiv/erlaubt,
  Outfit 0x9D26590D (Griff 0x10012); _SET_PERSCHAR_POSITION wird übernommen, spawnt aber nicht;
  _FORCE_DESPAWN setzt die Position auf den Plan-Ort zurück; **_FORCE_SPAWN_PERSCHAR_ASYNC mit Delegate 0 hat das
  Spiel abgestürzt — Delegate 0 nie wieder benutzen** (0x6938061DC7C7076C, params entity/any/int: any = Delegate).
- T31 (steht an, fährt der Nutzer): Hülle ausräumen, Position neben den Spieler setzen, synchron
  _FORCE_SPAWN_PERSCHAR, alles im selben Frame.

## Bisher fertig (offline)
- A1 outfit (neu, Session 2): F0010-F0012, T0008-T0010, topics/perschar-outfit.md. Charaktere werden per NAME-Hash
  gkeyed (player_jason=0x072B3FF4, player_lucia=0xD058819F); zwei Records pro Charakter (0x110 Outfit-Record mit
  +0x14 Outfit; 0x948 Named-Char-Record mit +0x10 (hash,handle)-Paaren, +0x18 Count, +0x20/+0x24 Active Outfit).
  _SET_PERSCHAR_OUTFIT schreibt [appearanceObject+0x14] und wendet es am Ped ueber 0x28556B0 an. Hypothese: ein
  gespawnter Lead ist unsichtbar, weil er das Modell hat, aber kein Outfit angewendet bekommt.
- A2 spawn-state (neu, Session 2): F0013-F0014, T0011, topics/perschar-spawn-state.md. Der 0x948 Named-Char-Record
  (Lookup 0x445600) haelt den ganzen PERSCHAR-Lifecycle: +0x00 Name-Hash, +0x10 (outfitHash,handle)-Paare,
  +0x18 Count, +0x20/+0x24 Active Outfit, +0x28 Schedule-Objekt, +0x38 Ped-Objekt, +0x48 Spawn-Target, +0x50
  Character-Objekt (Spawned-Flag bei +0x158+0x12). Drei State-Flags: _IS_PERSISTENT_CHARACTER_SPAWNED (logisch),
  _IS_PERSISTENT_CHARACTER_ENTITY_READY (Ped-Objekt +0x38 -> Appearance-Subobjekt, [sub+0xC0]!=0 && [sub+0xCC]),
  _SHOULD_PERSCHAR_SPAWN (Schedule-Eintrag [entry+0x15]). Entity-ready liest dasselbe Appearance-Subobjekt wie A1s
  0x28556B0 Outfit-Schreibpfad. Spawn: _ALLOW_PERSISTENT_CHARACTER_SPAWN (erlauben) + _FORCE_SPAWN_PERSCHAR_ASYNC
  (Ped erzeugen, entry+0x38) + Outfit anwenden (A1). _TAG_GET_PERSCHAR_INDEX (0x29BD103B42C45009) ist die
  Name-Hash -> PERSCHAR-Referenz Bruecke.
- A1 vitals (alt): F0001-F0004, T0001-T0003, topics/vitals.md — VI_SET_PED_VITAL ist nur Schaden; Slot-Layout
  bigstruct+0x188+i*24 (+0 current, +4 max, +0x10 created); -1 = Slot nicht angelegt.
- A2 proofs (alt): F0005-F0006, T0004-T0005, topics/proofs.md — 8-bit öffentliche Maske → 12 interne Bits;
  Bit→Schaden-Reihenfolge ist eine Hypothese (GTA-V-Reihenfolge).
- A3 money (alt): F0007-F0009, T0006-T0007, topics/money.md — GET/SET_PED_MONEY ist ein separates 16-bit-Wort
  (Komponente 0x4EDA820, +0x54); Bank = Summe der currency_cash-Einträge (0x7C407083) mit Container 0x33D93B8C.
  F0009 korrigiert F0008s params (Tabelle: ["int","uint","bool"]).
  **Hinweis (aufgelöst):** findings.jsonl:8 wurde korrigiert (params ["int","uint","bool"]); research_check.py
  läuft jetzt sauber (12 findings, 10 tests, EXITCODE=0).

## Nächste drei Aufgaben
1. A4: VI_CREATE_PED_ASYNC (managed-object-Zellen) + REQUEST_META_PED_COMPONENT (0x3CDF0F0): wie das Ped-Objekt
   (0x948 Record +0x38) erstellt wird und wie die Appearance angehaengt wird — der fehlende Schritt zwischen
   "Hülle" und "sichtbare Figur" (offline).
2. A3: Live-Tests T0008-T0011 für den Nutzer in-game (A1 outfit + A2 spawn-state verifizieren).
3. A5: Die vollstaendige "sichtbaren Lead spawnen" Sequenz zusammenstellen (ALLOW_SPAWN + CREATE_PED_ASYNC +
   FORCE_SPAWN_ASYNC + _SET_PERSCHAR_OUTFIT) und als Live-Test T0012 formulieren.
