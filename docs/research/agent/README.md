# Research agent: the files

The research agent's own folder (docs/forschungsagent.md says who it is and how it works). The agent writes only here;
everything else in the repository is read-only to it. `python -I tools/research_check.py` checks every file below and
must pass after each of the agent's writes.

| File | What | Who writes |
|---|---|---|
| `findings.jsonl` | One finding per line, append only (format below) | agent appends; the review sets `status` |
| `live-tests.jsonl` | In-game tests a finding needs, for the next test evening | agent appends; the review sets `status`, `result` |
| `topics/<topic>.md` | The reasoning behind findings on one topic, readable by a person | agent |
| `journal.md` | One line per work session: date, what was looked at, finding ids | agent, appended |
| `STATE.md` | Where the agent stopped and what is next (it reads this first after a restart) | agent, rewritten |

## findings.jsonl

One JSON object per line, UTF-8, no trailing commas. Ids are `F0001`, `F0002` ... in order, never reused.

```json
{"id": "F0001", "date": "2026-12-12", "kind": "name", "native": "0xD4074D363491668F",
 "current": "_0xD4074D363491668F", "proposed": "VI_GET_PED_VITAL_RATE", "params": ["entity", "int"], "ret": "float",
 "confidence": "inferred-medium",
 "evidence": ["native_handler --similar VI_GET_PED_VITAL: shares 02B84B60 with VI_GET_PED_VITAL_MAX only",
              "handler reads the ped and an index like VI_GET_PED_VITAL and returns a float from the same component"],
 "use": "LuzMenu Player tab: show how fast a vital drains (example only)",
 "live_test": "T0001", "supersedes": null, "status": "open"}
```

| Field | Values |
|---|---|
| `kind` | `name` (an unnamed native gets a name), `rename` (a named one is wrong), `params` (types or count), `behaviour` (what a named native does, its units, its limits), `engine` (an engine function or address without a native), `feature` (a menu feature that the natives allow), `correction` (an earlier finding was wrong: name it in `supersedes`) |
| `native` | the 64-bit id as `0x` + 16 hex digits, from `data/natives-1794606036.json`; `null` for `engine` and `feature` |
| `current` | the name the table has now |
| `proposed` | `kind` name/rename: UPPER_SNAKE, `VI_` prefix for a name that is the agent's own coinage rather than a known one; else `null` |
| `confidence` | `inferred-low`, `inferred-medium`, `inferred-high` (offline only; high needs two independent kinds of evidence), `needs-live` (can't be settled offline), `verified-live` (only after a live test with a result) |
| `evidence` | at least one line; each names its source: a tool command and what it showed, a file and line, a log line |
| `params`, `ret` | for `name`/`params`: the table's types `int uint float bool entity vector3 any`, plus `hash64` (a 64-bit model key in one cell), `string`, `ptr` (a pointer the native writes through); `ret` one of them or `null`; else leave both `null` |
| `live_test` | the `T....` id that would settle it, or `null` |
| `status` | `open` (written by the agent); the review sets `accepted`, `rejected` or `applied` (now in the native table) |

## live-tests.jsonl

```json
{"id": "T0001", "findings": ["F0001"], "risk": "read",
 "setup": "In game, on foot, dev mode on, a save you don't mind losing",
 "console": ["VI_GET_PED_VITAL me 0", "_0xD4074D363491668F me 0", "wait 10000", "VI_GET_PED_VITAL me 0"],
 "in_game": "sprint during the wait", "expect": "the rate is not 0, and the vital fell by about rate x 10 s",
 "status": "open", "result": null}
```

`risk`: `read` (reads only), `state` (changes the game, can be undone), `save` (could reach the save: missions, flow,
money, the story), `crash` (wrong arguments could crash the game). `console` lines are LuzConsole syntax
(docs/dev-mode.md); they go into `mods\Luz\dev\LuzConsole.run` on the test evening, the output into `LuzConsole.log`.
