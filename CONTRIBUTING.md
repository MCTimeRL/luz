# Working on LuzHook

How a change goes from an idea to a release: [docs/workflow.md](docs/workflow.md). The short version:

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
