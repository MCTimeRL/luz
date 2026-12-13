# Vitals (A1): what the six VI vitals are and how they work

Findings: F0001 (SET is damage-only), F0002 (the unnamed sibling), F0003 (slot structure), F0004 (the open
questions). Live tests: T0001 (name the six), T0002 (SET behaviour), T0003 (who creates the slots).

All addresses are RVAs in the Xbox Series build 1.0.2.1 (`game_scarlett_master.exe`, PE timestamp 1794606036).

## The four natives

| Native | Id | Handler | Cells | What it does |
|---|---|---|---|---|
| `VI_GET_PED_VITAL` | `0x8A0D044446E8FB87` | `0x4BCB960` | entity, int | current value of vital `index` |
| `VI_GET_PED_VITAL_MAX` | `0x9B2B5774602469A3` | `0x4BCD1B0` | entity, int | max value of vital `index` |
| `VI_SET_PED_VITAL` | `0xC3357AF4A6E5DEC9` | `0x4BD79E0` | entity, float, int | **lower** vital `index` (damage) |
| `_0xD4074D363491668F` | `0xD4074D363491668F` | `0x4BCA200` | entity, float, int, bool | same as SET, gated by the bool |

The first three are `verified-descriptive` (named and behaviour-checked). The fourth is `unnamed`.

## The engine path

Every one of the four resolves the ped to a `CPed*` with the shared resolver `0x526e340`, then calls a small
engine function:

- GET → `0x4BEA900(ped, index) -> float`
- GET_MAX → `0x4BE9730(ped, index) -> float`
- SET → `0x4BE2480(ped, value, index)`, which is literally `mov r9b, 1; jmp 0x4BE2490`
- the sibling → `0x4BE2490(ped, value, index, bool)`

So `VI_SET_PED_VITAL` is exactly the sibling called with `bool = 1`.

### The slot lookup: `0x2B84B60(component, index) -> slot*`

```
cmp  edx, 5            ; index > 5 -> fallback
call 0x4DB7B80         ; component = resolve(ped+0x9C)
test rax, rax          ; null -> fallback
mov  rax, [rax+0x20]   ; bigstruct = component->+0x20
lea  rax, [rax + index*24 + 0x188]   ; slot
```

- `0x4DB7B80` is the **generic component lookup** (not vitals-specific): it resolves the dword handle at
  `ped+0x9C` to a component structure. It is also used by `IS_ENTITY_IN_AIR`, `GET_PED_LAST_DAMAGE_BONE`,
  `WAS_PED_KILLED_BY_TAKEDOWN`, `_GET_PED_DAMAGE_CLEANLINESS`, ... (`--callers 0x4DB7B80`). The vitals component
  is one of many components a ped carries.
- The component has a pointer at `+0x20` to a "bigstruct". The six vital slots live at `bigstruct + 0x188 + i*24`
  (24 bytes each). The `0x188` bytes before the slots are other per-ped data of the same component.

### The slot layout (24 bytes)

| Offset | Type | Meaning |
|---|---|---|
| `+0x00` | float | current value (GET reads this) |
| `+0x04` | float | max value (GET_MAX reads this) |
| `+0x10` | ptr | "created" pointer; **0 = slot not created** |

GET and GET_MAX both check `[slot+0x10] == 0` and return the float at `0x5fc6f48` when it is empty. That constant
is `-1.0f` (raw bytes `000080bf`, verified). This is exactly the `-1` the live test saw for every index under
VODKA: the slots were not created there.

## Why VI_SET_PED_VITAL can only lower a vital

`0x4BE2490` (the shared SET body) does not write the slot directly. It computes a delta and calls the damage
function `0x2B836F0`:

```
current = [slot+0]
delta   = min(current - value, current)
write   only if  bool==1  AND  value < current  AND  current > 0
```

Decoded from the SSE (`vsubss/vminss/vcmpltss/vandps` block): the write is skipped unless `value < current` and
`current > 0`. The value passed to the damage function is the **decrease** (`min(current-value, current)`), never
the target. So:

- `value >= current` -> no write (cannot raise a vital).
- `current <= 0` -> no write.
- otherwise -> the vital is lowered by `current - value` (clamped so it does not go below 0).

`0x2B836F0` is the same engine function `APPLY_DAMAGE_TO_PED` uses (`--callers 0x2B836F0`), so `VI_SET_PED_VITAL`
is a damage call, not a setter. **Consequence for LuzMenu:** the vitals page cannot "fill" a vital with
`VI_SET_PED_VITAL`; "Alles auffüllen" needs another route (the int health via `SET_ENTITY_HEALTH`, or a direct
slot write, which would need the slot to exist).

The sibling's bool: `bool=1` behaves exactly like `VI_SET_PED_VITAL`; `bool=0` is a no-op. The hint file's layout
guess (`SET_FORCE_STEP_TYPE`) is wrong — the handler shares the vitals engine and the damage path.

## What is still open (needs live)

1. **The six names.** Which index is health, stamina, hunger, ... is only knowable in game (T0001): read all six,
   then eat / sprint / take a punch / swim / sleep and see which moves.
2. **Who creates the slots.** No native initialises them, and under VODKA they never are created. T0003 traces
   around the moment they first become non--1 to find the creator.
3. **Whether the slots exist in normal play at all.** If they are only created in specific contexts (a mission, a
   specific state), the vitals page may show "nicht aktiv" for most of the time — which is already the planned
   behaviour in the concept.
