# Outside sources for the research agent

Read-only input. Nothing here is a finding: a hint becomes one only with the agent's own evidence (README.md one level
up, rule 1).

## unnamed-hints.jsonl

One line per native that `data/natives-1794606036.json` has as `unnamed` (4,776), built on 2026-12-12 from two public
databases for the same build (Xbox Series 1.0.2.1, PE timestamp 1794606036):

| Field | From | What it says |
|---|---|---|
| `id`, `current`, `namespace`, `rva`, `params`, `ret` | our table | the native as we have it |
| `modpapi_name`, `modpapi_confidence` | modpapi | a name that database gives it (207 natives); `scout-high` = from the scout tool, `vi-natives` = from a third-party catalog, `inferred-*` = from the code layout. Not checked by us. |
| `layout_bracket` | modpapi | the named natives on either side in the game's code. The handlers are laid out in the order of their names' sort key, so the name most likely sorts between the two (e.g. between `SET_PED_MAX_TIME_UNDERWATER` and `SET_PED_MONEY`: a `SET_PED_M...` name). The strongest single hint here. |
| `candidates` | modpapi | ranked name guesses with a signature cost (lower is better) and a margin to the next |
| `call_sites`, `programs` | modpapi | how often game scripts call it, and from how many script programs |
| `param_evidence`, `return_evidence`, `pointer_access`, `hash_args` | modpapi | how the wrappers treat each argument (a ped, a bool, a hash ...) |
| `ref_gta5db`, `ref_rdr3db` | modpapi | the GTA V / RDR2 native it may correspond to |
| `scout`, `async_callers`, `task_type` | modpapi | further tool output, as given |
| `openrage_usage` | openRAGE | `calls` (script call sites) and `scripts` (programs) for its handler address |
| `openrage_returns` | openRAGE | a guessed return type, where it has one |

Sources and licences:

- modpapi/scripthook-vi, `nativedb/db/1794606036/natives.json` (commit 1c13ee4, 2026-12-12), CC BY 4.0. The same
  database our table comes from (data/LICENSE-nativedb).
- openRAGE-org/gta6-natives, `natives/xbox-scarlett-1.0.2.1/natives/*.json` (commit 1dbb94f, 2026-12-07), CC0 1.0.
