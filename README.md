![LuzHook · Runtime & SDK](docs/brand/hero.png)

<div align="center">

[Luz](https://github.com/acuteflower/luz) · [LuzMenu](https://github.com/acuteflower/luzmenu) · **LuzHook**

[Interactive preview](https://acuteflower.github.io/luzhook/) &nbsp; · &nbsp; [Releases](https://github.com/acuteflower/luzhook/releases) &nbsp; · &nbsp; [Contribute](CONTRIBUTING.md) &nbsp; · &nbsp; [Deutsch](README.de.md)

</div>

# LuzHook · Runtime & SDK

LuzHook loads the plugins in your Luz folder. It ships with the Luz mod manager, the LuzMenu trainer and a C++ SDK. This repository builds all three components.

> **v1.0.0 · In testing** &nbsp; The first release is in preparation. In-game verification is pending. Offline story mode only.

## Preview

<table>
<tr><th>Follow plugin feedback</th><th>Catch conflicting bindings</th><th>Reload a setup</th></tr>
<tr><td width="33%"><a href="docs/brand/en-history.png"><img alt="Follow plugin feedback" src="docs/brand/en-history.png" width="100%"></a></td><td width="33%"><a href="docs/brand/en-keys.png"><img alt="Catch conflicting bindings" src="docs/brand/en-keys.png" width="100%"></a></td><td width="33%"><a href="docs/brand/en-profiles.png"><img alt="Reload a setup" src="docs/brand/en-profiles.png" width="100%"></a></td></tr>
</table>

_Rendered with sample data and original artwork. Select the image for full size._

- **Follow plugin feedback** · LuzHook, Luz and LuzMenu share a notification history. Open History in F3 to review the last 32 events and changes from the current session.
- **Catch conflicting bindings** · A mod manifest describes its shortcuts and settings. Luz uses it to flag shared keys and show which other plugin uses them.
- **Reload a setup** · Save a selection of mods in Luz. Switch profiles with F7 and use Insert to reload plugins that support it. Layer mods take effect after a restart.

## Quick start

LuzHook builds the complete package for Windows x64. Keep the three components together. This repository hosts the source, build scripts, tests and SDK.

[Build instructions](https://github.com/acuteflower/luzhook#building) · [Installation](https://github.com/acuteflower/luzhook#install) · [Plugin SDK](docs/plugins.md) · [Source](https://github.com/acuteflower/luzhook/tree/main/sdk/inc)

| Key | Action |
| --- | --- |
| <kbd>F3</kbd> | Manage plugins with Luz |
| <kbd>F2</kbd> | Open LuzMenu |
| <kbd>F7</kbd> | Switch profiles |
| <kbd>Insert</kbd> | Reload the plugins |

## Pull requests welcome

A small reproducible test, a clearer SDK example or a compatibility report for your layer is a good first contribution. [Open an issue](https://github.com/acuteflower/luzhook/issues/new/choose) · [Contribution guide](CONTRIBUTING.md)

## Install

The first binary release is awaiting in-game verification. To test a local build, follow **Building** below.
Close the game, back up your mods and settings, then run this from your build's staging directory.

```powershell
.\install.ps1 -Mods "<layer>\mods"
```

The installer copies the runtime and plugins together. It moves legacy ViceHook and ViceMenu files into a dated backup folder. It can overwrite files from a previous LuzHook installation. Choose just one layer's mods folder.

| Component | Location | Control |
|---|---|---|
| LuzHook | `mods\LuzHook.dll` | Insert reloads plugins |
| Luz | `mods\Luz\Luz.asi` | F3 opens the manager |
| LuzMenu | `mods\Luz\LuzMenu.asi` | F2 opens the trainer |

Check [layer paths](docs/layers.md) and [the plugin guide](docs/plugins.md). The startup log is in `mods\Luz\LuzHook.log`.
Keep the game, saves, credentials and private logs out of public issues.

## Building

Use Windows x64, Visual Studio 2022 with Desktop C++, a recent Windows SDK, CMake 3.21 or newer and Python 3.
Run from the root of this repository. The test tools use Direct2D and a D3D11 device.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
powershell -ExecutionPolicy Bypass -File tools\test.ps1
cmake --install build --prefix stage --config Release
```

[Kurzanleitung auf Deutsch](docs/quickstart-de.md) · [Manager and trainer](luz/README.md) · [SDK headers](sdk/inc) · [Manifest schema](luz/manifests/luz.schema.json) · [Developer mode](docs/dev-mode.md) · [Changelog](CHANGELOG.md)

## Credits

LuzHook builds on [ViceHook](https://github.com/0x000NULL/vicehook) by Ethan Aldrich and contributors (MIT).
Native names and types come from ScriptHook VI's NativeDB (CC BY 4.0). MinHook is by Tsuda Kageyu (BSD 2-Clause).
See [NOTICE.md](NOTICE.md) for attribution and licensing.


---

[MIT](LICENSE) · [Third-party notices](https://github.com/acuteflower/luzhook/blob/main/NOTICE.md) · Independent fan project for offline story mode. Unaffiliated with Rockstar Games or Take-Two Interactive.
