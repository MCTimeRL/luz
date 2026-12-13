# Third-party material

## ViceHook (MIT)

LuzHook is based on [ViceHook](https://github.com/0x000NULL/vicehook) 0.9.0 by Ethan Aldrich and its contributors,
MIT licensed (its copyright line is kept in LICENSE). Its git history is part of this repository's.

## GTA VI NativeDB (CC BY 4.0)

`data/natives-1794606036.json` is the GTA VI NativeDB from
[ScriptHook VI](https://github.com/modpapi/scripthook-vi) (`nativedb/db/1794606036/native_table_full.json`,
commit `505c54a`), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
(`data/LICENSE-nativedb`). It is included unchanged.

`sdk/inc/natives.h` and `src/native_table.inc` (the console's and tracer's name table) are adapted
from it: `tools/gen_natives.py` turns each entry into a C++ wrapper and a table row.
Names, ids, argument types and confidence come from that database; LuzHook binds each id to its
handler in the running game itself.

The licence covers only the rights its contributors hold in the database. It grants nothing over
GTA VI or other Rockstar Games / Take-Two material or trademarks.

No code from ScriptHook VI is used. `docs/SPAWNING.md` cites findings from its documentation, marked
*(SHVI)* there.

## Native names from public lists

`data/natives-names-1794606036.json` (built by `tools/merge_names.py`) adds names, aliases and parameter names to the
table above, from three public lists for the same build:

- [ragetools/vi-natives](https://github.com/ragetools/vi-natives) (`natives.json`, `dist` branch, read 2026-12-12).
  The repository states no licence. Only facts are taken (which name and parameter names belong to which native id,
  and the confidence label); no descriptions or other text. Each entry links to its page on rage.tools.
- [letilav0/VISE](https://github.com/letilav0/VISE) (`profiles/natives.1.0.2.1.json`), MIT, Copyright (c) its authors.
- [NotHGM/gta6-hash-database](https://github.com/NotHGM/gta6-hash-database) (`data/natives/natives.tsv`), MIT for its
  own work, Copyright (c) its authors; the names in it come from several sources it lists.

The wrappers and table rows `tools/gen_natives.py` makes for these names are generated as described above.

## MinHook (BSD 2-Clause)

LuzHook links [MinHook](https://github.com/TsudaKageyu/minhook) v1.3.3 by Tsuda Kageyu, fetched at
build time. Copyright (C) 2009-2017 Tsuda Kageyu. BSD 2-Clause licence. See [the full licence](docs/LICENSE-Minhook.txt).

## miniz (MIT)

LuzInstaller links [miniz](https://github.com/richgel999/miniz) v3.0.2 by Rich Geldreich and contributors, fetched at
build time under the MIT licence, for safe ZIP archive extraction.

## Game

LuzHook contains no game code, data or assets. It needs your own dump of the game and
[VIctory](https://github.com/trustno1-coder/VIctory-NVIDIA) to run it. GTA VI is a trademark of
Take-Two Interactive. This project is not affiliated with Rockstar Games, Take-Two, the VIctory
authors, or the authors of Script Hook V.
