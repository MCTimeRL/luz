# Money (A3): the two HUD counters, the bank, and the separate GET/SET_PED_MONEY value

Findings: F0007 (GET/SET_PED_MONEY is a separate 16-bit value), F0008 (the bank is a second inventory
container). Live tests: T0006 (read the bank counter), T0007 (prove GET/SET_PED_MONEY is separate).

All addresses are RVAs in the Xbox Series build 1.0.2.1 (`game_scarlett_master.exe`, PE timestamp 1794606036).

## What the cash actually is

From `docs/MONEY-LOOKS-MOVEMENT.md` (section 1) and `src/cash.cpp`: the story cash is **not** a native value.
It is the inventory item `currency_cash` (joaat `0x7C407083`). `_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID`
sums its entries. There is no native that writes it — `src/cash.cpp` writes the entry amounts directly by finding
the entries in memory.

The HUD shows **two** counters:
- **Pocket** — container `0x7B78A969`
- **Bank** — container `0x33D93B8C`

## The count native and the container field

`_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID` (id `0x368842118780FA2`, handler `0x3E8A820`) calls the walk
`0x3EA75E0(inventory, itemid, filterBool)`. The walk's matcher `0x2EB6CA0` is the key:

- For each inventory entry it compares the dword at **`[entry+0x40]`** (the entry's **container**) against a filter.
- The special filter value `0xA1212100` means "any container".
- When it matches, it adds the int64 at `[entry+0x18]` (the entry's amount).

So **every cash entry carries its container at `[entry+0x40]`**. That is what separates the pocket from the bank:
the same `currency_cash` item, in two containers.

### Reading the bank (offline basis)

The bank balance is the sum of `currency_cash` (`0x7C407083`) entries whose `[entry+0x40] == 0x33D93B8C`.
`src/cash.cpp` already scans for `0x7C407083` to find the pocket entries; extending the scan to also read
`[entry+0x40]` and sum the `0x33D93B8C` entries gives the bank. T0006 confirms the bank sum matches the HUD.

## The separate GET/SET_PED_MONEY value (do not confuse)

`GET_PED_MONEY` (id `0x45784518C096EBA4`, handler `0x4BCD440`) and `SET_PED_MONEY` (id `0x797B3E4A563769F1`,
handler `0x4BDA140`) are **corroborated** natives, but they are a **different** money value:

- `GET_PED_MONEY` → `0x4BE9680(ped)`: `component = 0x4EDA820(ped+0x9C)`; returns the **16-bit word** at
  `[component+0x54]`.
- `SET_PED_MONEY` → `0x4BE03F0(ped, amount)`: writes `word [component+0x54] = amount` and sets
  `byte [component+0x56] = 1` (a dirty flag), but **bails when amount is 0 or negative** (so it cannot be set to 0).
- `0x4EDA820` is a component lookup gated on the type mask `0x60000` (a "money" component).

Consequences:
- It is a **16-bit** value (max 65535) — far too small to be the cash or the bank.
- It is **not** the inventory `currency_cash` and **not** the bank counter.
- It cannot be set to 0 or a negative value.

So for LuzMenu's cash display and the "set cash" action, use the inventory route (`src/cash.cpp`), **not**
`GET/SET_PED_MONEY`. T0007 proves the separation in game.
