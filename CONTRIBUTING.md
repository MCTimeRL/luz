# Contributing to Luz

[Propose a collaboration · Kooperation vorschlagen](https://github.com/acuteflower/luz/issues/new?template=collaboration.md) · [In-game captures · Spielaufnahmen](docs/brand/ingame/README.md)

Pull requests are welcome. A small reproducible test, a clearer SDK example or a compatibility report for your layer is a good first contribution.

- **Everything is here:** LuzHook (`src`, `sdk`), Luz and LuzMenu (`luz`), the tests, tools, examples and the website (`brand/site` makes `docs` and the READMEs; edit the texts there, not the generated files). Update the English and German copies together.
- **Reports** belong in [Issues](https://github.com/acuteflower/luz/issues/new/choose). Search first, include steps and explain what you expected.
- **Visual changes** benefit from before and after images. Name the resolution, scaling, language and input device. Say whether the image is from the game or the offline renderer.

Fork the repository, make a topic branch and send a focused pull request to main. Describe your tests and any checks still needed. Do not upload game files, saves, memory dumps, private logs, credentials or other people's artwork.

## Auf Deutsch

Beiträge sind willkommen, alles liegt in diesem Repository: LuzHook, Luz, LuzMenu, Tests, Beispiele und die Webseite
(Texte in `brand/site/site.py`). Beschreibe das Problem, deine Lösung und deine Tests.
Bitte entferne private Daten aus Bildern und teile keine Spieldateien oder Speicherabbilder.

## Before a commit

```
cmake --build build --config Release
powershell -ExecutionPolicy Bypass -File tools\test.ps1
```

`tools\test.ps1` runs every check that needs no game, as CI does. After a change to Luz or LuzMenu, look at the
pictures it wrote to `%TEMP%\luz-shots`: the cards drawn off screen.

## Rules

- **One topic per commit.** The message says what changed and why, in plain words.
- **Logic that needs no game** goes where a test can reach it (`luz/src/core`, `luz/src/menu/player.h`, the hook's
  parsers) and gets a check in `luz/tests/coretest.cpp` or `tests/`.
- **A new export** is declared in `sdk/inc/main.h` with which thread may call it; Luz's plugins bind it in
  `luz/src/hosts/luzhook.*`.
- **A new engine address** is a byte pattern in `src/patterns.cpp` with a check in `tests/selftest.cpp`, never a
  fixed address, and its feature turns itself off when the pattern is not found.
- **Texts** in Luz and LuzMenu are English in the code, German in their tables (`german()` in `luz/src/ui/screen.cpp`
  and `luz/src/menu/menu.cpp`); manifest texts in the manifest's `i18n`.
- **Settings** a plugin reads go into `mods\Luz\settings\<Plugin>.ini`, with a manifest in `luz/manifests`, so Luz
  shows them.
- **In game before a release:** every feature of a release has been run in game (VODKA first), and the release notes
  say where and when.
- **Credits:** ViceHook's copyright stays in LICENSE; research taken from elsewhere says where it came from.
