# PERSCHAR spawn state: what decides "in the world" vs "shell"

Follow-up to perschar-outfit.md (A1). A1 established how a character's appearance (outfit) is stored
and applied. A2 establishes the state machine that decides whether a registered PERSCHAR is actually
spawned as a visible entity in the world ("in the world") or just a registered record ("shell" / Hülle).

## The 0x948 named-character record (lookup 0x445600)

The main per-character record. `0x445600(nameHash)` returns it (used by IS_SPAWNED, ALLOW_SPAWN,
SCHEDULE_ENTRY, and the async spawn). Fields:

| offset | type | meaning |
|---|---|---|
| +0x00 | dword | the character name hash (the key) |
| +0x10 | qword | pointer to the (outfitHash, handle) pair array |
| +0x18 | word | number of pairs in that array |
| +0x20 | dword | active outfit hash (bool = 0) |
| +0x24 | dword | active outfit hash (bool = 1) |
| +0x28 | qword | pointer to the schedule object |
| +0x38 | qword | pointer to the character/ped object (the actual spawned entity holder) |
| +0x48 | qword | spawn target (if null → spawn via 0x16c3fd0, else via 0x28553b0) |
| +0x50 | qword | pointer to the character object (holds the spawned flag) |
| +0x120 | dword | schedule plan hash (A1) |
| +0x130 | qword | sub-entries |
| +0x138 | word | sub-entry count |

The schedule object (record+0x28):
- +0x10 dword — current schedule entry index
- +0x58 — checked by 0x5307fe0 for "active"

The character object (record+0x50):
- +0x158+0x12 byte — the "spawned" flag

## The three state flags

### 1. "Spawned" — `_IS_PERSISTENT_CHARACTER_SPAWNED` (0x39740738427EBD93)
Handler 0x4BD1F30, args (entity), ret bool.
`0x445600(nameHash)` → `[entry+0x50+0x158+0x12]` (byte). The logical "this character is spawned" flag.

### 2. "Entity ready" — `_IS_PERSISTENT_CHARACTER_ENTITY_READY` (0xCD0642905E055F22)
Handler 0x4BD1E70, args (int), ret bool.
`0x4FCD1C0(nameHash)` (the 0x110 outfit record) → `[record+0x180]` (the ped) → `[ped+0x38]` (appearance
sub-object) → `([sub+0xC0] != 0) && [sub+0xCC]`. The actual "the ped entity exists and its appearance is
ready" flag. This is the one that is FALSE for a shell (T30: parked Jason has entity-ready false).

### 3. "Should spawn" — `_SHOULD_PERSCHAR_SPAWN` / `_SHOULD_PERSCHAR_USE_SCHEDULE` (0x1EACA8EBBB21066A)
Handler 0x4BDBFC0, args (int, int), ret bool.
`0x4FCD1C0(nameHash)` exists AND arg1 != 0 AND the schedule entry passes: `0x12f060(arg1)` → `[entry+0x15]`
(byte). This is the schedule-driven decision: the schedule says "this character should be in the world now".

## The spawn action

### `_ALLOW_PERSISTENT_CHARACTER_SPAWN` (0x21705E64B07E152E)
Handler 0x4BC6840, args (entity), ret none.
`0x445600(nameHash)` → `0x589D530(entry+0x48, entry+0x50, 1)`:
- if entry+0x48 is null → `0x16C3FD0(entry+0x50, 1)`
- else → `0x28553B0(entry+0x48, 1)`
This "allows" the spawn (permits the character to be in the world).

### `_FORCE_SPAWN_PERSCHAR_ASYNC` (0x6938061DC7C7076C)
Handler 0x4BCA2A0, args (entity, any, int), ret any (task).
`0x445600(nameHash)` → `entry+0x38` (the ped object):
- if entry+0x38 is null → return (nothing to spawn)
- `0x4FDEC90(entry+0x38)` — if it returns non-zero (already spawned/ready), skip
- else `0x192D780(...)` builds a spawn request and `0x28558C0(entry+0x38, request)` queues the spawn task
This is the async native that actually creates the ped from a shell.

### `_GET_SCHEDULE_CURRENT_ENTRY_OF_PERSCHAR` (0x36D5CFBB96879B6A)
Handler 0x4BCE6D0, args (entity), ret int.
`0x445600(nameHash)` → `entry+0x28` (schedule object) → `0x5307FE0(schedule+0x58)` (active check);
if active return 0, else return `schedule+0x10` (current entry index).

## What "shell" vs "in the world" means

- **Shell (Hülle):** the 0x948 record exists (the character is registered: name hash, outfit, schedule)
  but `entry+0x38` (the ped object) is null or the entity-ready flag is false. No actual ped in the world.
  This is the parked state (T30).
- **In the world:** `entry+0x38` is set, the spawned flag `[entry+0x50+0x158+0x12]` is 1, and the
  entity-ready flag is 1. The ped exists and its appearance is applied.

The transition shell → in-the-world is: ALLOW_SPAWN (permit) + FORCE_SPAWN_PERSCHAR_ASYNC (create the ped)
+ the outfit applied (A1). The story's T27 recipe (Plan 0 + Despawn + Spawn in the same frame) does exactly
this: it sets the schedule so "should spawn" is true, clears the old shell, and spawns a fresh ped with the
outfit.

## Relationship to A1

The 0x110 outfit record (0x4FCD1C0) and the 0x948 named-char record (0x445600 / 0x1AAA7A0) are both keyed by
the name hash. The 0x110 record's +0x180 and the 0x948 record's +0x38 both point at the ped. A1 is the
appearance (what the ped looks like); A2 is the lifecycle (whether the ped exists at all). To make a lead
visible you need BOTH: the ped to exist (A2: spawn) and the outfit to be applied (A1).

## Open questions

- Whether 0x445600 and 0x1AAA7A0 return the same 0x948 record (one by name hash, one by index) or two
  related records.
- The exact role of entry+0x48 vs entry+0x50 (both are "character object" pointers; +0x48 is the spawn
  target, +0x50 holds the spawned flag).
- Whether forcing the spawned flag `[entry+0x50+0x158+0x12]` to 1 directly (without the async spawn) makes a
  shell visible, or whether the ped object (entry+0x38) must be created first.
