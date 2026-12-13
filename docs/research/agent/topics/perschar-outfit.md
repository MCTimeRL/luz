# PERSCHAR outfit: how a character's appearance is stored and applied

The question (A1, luzlink live-tests.md §2): why is a spawned lead invisible (T07, T29: alpha 0,
no body, only a name tag), and how does a spawned ped get the PERSCHAR outfit?

## The character key

Every PERSCHAR native is keyed by a **character name hash**, not a ped. `VI_GET_PERSCHAR_CHARACTER_HASH`
returns it (duo.md: Lucia = -799506017 = 0xD058819F, Jason = 120274932 = 0x072B3FF4). The hints confirm the
script literals are the joaat of the names: `player_lucia` (0xD058819F), `player_jason` (0x072B3FF4). So the
"index" argument of the PERSCHAR natives is this name hash.

## Two records per character

The disassembly shows **two separate records** per character, both keyed by the name hash:

### 1. The 0x110-byte "outfit record"
Hash map: table `0x78b0dc8`, count `0x78b0dc0`, lookup `0x4FCD1C0(hash)`. Entry size 0x110 (272) bytes.
- `+0x14` dword — the outfit (what `_GET_PERSCHAR_OUTFIT` returns; 0 for both leads in T25b)
- `+0x08` qword — an "appearance object" pointer; if non-null, `_SET_PERSCHAR_OUTFIT` uses it directly
- `+0x10` dword — an id used as a fallback lookup (global list `0xa9ec8e0`)
- `+0xA0` dword — an id used as a fallback lookup (map `0x1FAF2C0`, 0x1310-byte entries)

`_GET_PERSCHAR_OUTFIT` (handler 0x4BCDFE0) calls `0x4FCD1C0(charHash)` → returns `[record+0x14]`.

### 2. The 0x948-byte "named character record"
Sorted array: table `0x78aba10`, count `0x78aba18`, binary search on `[entry+0]` (the name hash).
Entry size 0x948 (2376) bytes.
- `+0x00` dword — the character name hash (the key)
- `+0x10` qword — pointer to an array of (outfitHash, handle) dword pairs
- `+0x18` word — number of pairs in that array
- `+0x20` dword — active outfit hash (bool = 0)
- `+0x24` dword — active outfit hash (bool = 1)
- `+0x120` — schedule plan hash (duo.md, via 0x12F050)
- `+0x130` — sub-entries (duo.md)
- `+0x138` word — sub-entry count (duo.md)

`_GET_ACTIVE_PERSCHAR_OUTFIT_HASH` (handler 0x3E848E0, table name `_GET_NAMED_CHARACTER_INDEXED_VALUE`)
calls `0x1AAA7A0(charHash, bool, out)` → writes `[record + 0x20 + bool*4]` to *out.

`_GET_HANDLE_OF_PERSCHAR_OUTFIT` (handler 0x3E85A00) calls `0x1143180(charHash, outfitHash, out)`:
1. checks charHash is registered (list `0x78aba58`, count `0x78aba68`)
2. checks outfitHash exists in the outfit collection (`0xaae3b70`, via `0xc89690`)
3. binary-searches the 0x948 record, reads the (hash, handle) pair array at `record+0x10` (count at
   `record+0x18`), and returns the handle that follows the matching outfitHash
4. if not found, returns the global default at `0x98f7828`

This is exactly the T30 data: parked Jason had outfit 0x9D26590D with handle 0x10012.

## The natives and their engine paths

| native | id | engine | what it does |
|---|---|---|---|
| `_GET_PERSCHAR_OUTFIT` | 0x8213FCAC2369AA2B | 0x4BE9410 → 0x4FCD1C0 | returns [outfitRecord+0x14] |
| `_SET_PERSCHAR_OUTFIT` | 0x12E2F421D207632D | 0x4BDFAD0 → 0xDDDF80 → 0x28556B0 | resolves the appearance object, writes [obj+0x14]=outfit, applies to the ped |
| `_GET_ACTIVE_PERSCHAR_OUTFIT_HASH` | 0x191BF9A5317725A0 | 0x1AAA7A0 | returns [namedCharRecord+0x20+bool*4] |
| `_SET_ACTIVE_PERSCHAR_OUTFIT_HASH` | 0xD6F4C201E1AFE58E | 0x2771980 | binary-searches the record, validates the outfit, sets [record+0x24] when bool |
| `_GET_HANDLE_OF_PERSCHAR_OUTFIT` | 0x0E21C2761D0FB0EB | 0x1143180 | returns the handle from the (hash,handle) pair array |
| `VI_REQUEST_PED_OUTFIT_ASYNC` | 0x0D705C30D6E46F42 | 0x3E986C0 → 0x1E33A00 | async task that requests the outfit for a specific ped (manager 0x98f77a8) |
| `VI_CREATE_PED_ASYNC` | 0x84FAC91ED5FE7B56 | 0x4BEDAB0 → 0x115B2F0 | creates a ped (global counter at 0xaad3cd0) |
| `REQUEST_META_PED_COMPONENT` | 0x79066333149CF13C | 0x3CDF0F0 | builds a "meta component" id from a component-id array (partially understood) |

`_SET_PERSCHAR_OUTFIT` (0x4BDFAD0) is the write path:
1. `0x4FCD1C0(charHash)` → the 0x110 outfit record
2. if `[record+8]` (appearance object) is non-null → use it; else resolve it via `[record+0xA0]` (map
   0x1FAF2C0) or `[record+0x10]` (list 0xa9ec8e0)
3. `0xDDDF80(appearanceObject, outfitHash)` → validates the object (entry+0x21c index, 3-element array)
4. `0x28556B0(appearanceObject, outfitHash, 0)`:
   - `mov dword [obj+0x14], outfitHash` — **the write**
   - `[obj+0x180]` = the ped; `[ped+0x38]` = an appearance sub-object
   - validates the model hash (`[sub+0x1b0]`) against the table at 0xabb6918, sets `[sub+0xCE]=1`
   - copies appearance data from `[sub+0xC0]/[sub+0xC8]`; if a flag byte `& 0xE == 2`, calls the vtable at
     `[sub+0xC0]` (0xC3C670) to **apply the appearance to the ped**, then resets it to defaults

`_SET_ACTIVE_PERSCHAR_OUTFIT_HASH` (0x2771980) is what the game's own `PlayerAppearanceManager.SetOutfit`
calls (hint: async_caller). It binary-searches the 0x948 record, resolves the appearance object via
`0x5168730(charHash)` (global `0xa9ec8e8`, a hash of character objects), validates the model, and when the
bool argument is set it writes the new active outfit hash to `[record+0x24]` (after checking it differs from
the current `[record+0x24]` and is not the special 0x3DB5F65A).

## What the game does (from the hints)

- `PlayerAppearanceManager.SetOutfit` → `0xD6F4C201E1AFE58E` (SET_ACTIVE_PERSCHAR_OUTFIT_HASH) with
  (nameHash, outfitHash, bool)
- `MissionSupportOutfits.RequestOutfit` / `PedMethods.SetOutfitAsync` → `0x0D705C30D6E46F42`
  (VI_REQUEST_PED_OUTFIT_ASYNC)
- The most common outfit hash in the script literals is 0x9D26590D (Jason's active outfit, matches T30)

## Why a spawned lead is invisible (hypothesis)

A ped spawned with `spawn ped` (CREATE_PED with the lead's model hash) has the **model** but no **outfit**.
The visible appearance (skin, clothes) comes from the PERSCHAR outfit, which is applied to a ped through the
appearance object (0x28556B0). Without it, the ped renders with alpha 0 (no visible skin) — only the name
tag (from the PERSCHAR identity) shows. This matches T07/T29 exactly.

To make a spawned lead visible, the PERSCHAR outfit must be applied to the spawned ped. The native that takes
a specific ped is `VI_REQUEST_PED_OUTFIT_ASYNC(ped, ...)`. The exact meaning of its non-entity arguments
(int, any, int) is not yet resolved — the handler packs {ped, int, any} and the engine reconstructs a
handle+tag pair and looks the "any" up in a map. This is the open part that the live test must pin down.

## Open questions

- The argument meaning of `VI_REQUEST_PED_OUTFIT_ASYNC` (arg1 int, arg2 any, arg3 int)
- Whether `_SET_PERSCHAR_OUTFIT` (which operates on the character record, not a specific ped) affects a
  spawned ped or only the "real" PERSCHAR
- Whether `REQUEST_META_PED_COMPONENT` is the piece that attaches the appearance to a newly spawned ped
- The exact role of the two "managed object" cells in `VI_CREATE_PED_ASYNC` (arg0 and arg6/7, the `any` args)
