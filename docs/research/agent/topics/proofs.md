# Proofs (A2): how SET/GET_ENTITY_PROOFS work and which bits protect from what

Findings: F0005 (the mechanism), F0006 (the bit→damage-type mapping, needs live). Live tests: T0004 (read the
real bit layout), T0005 (map each bit to a damage type).

All addresses are RVAs in the Xbox Series build 1.0.2.1 (`game_scarlett_master.exe`, PE timestamp 1794606036).

## The two natives

| Native | Id | Handler | Cells |
|---|---|---|---|
| `SET_ENTITY_PROOFS` | `0x9076F4470511F663` | `0x3C14AC0` | entity, int (proofMask), bool (enabled) |
| `GET_ENTITY_PROOFS` | `0x05EF7715930F2528` | `0x3C0A600` | entity → uint (bitmask) |

Both are `corroborated`. Note the signature is `(entity, int, bool)` — **not** the GTA V 8-boolean form. The
`int` is a bitmask.

## The engine path

### SET: `0x3C14AC0` → `0x5BF2B60` → `0x5BF2BC0` → `0x3DD960`

1. `0x5BF2B60(entity, proofMask, enabled)` resolves the **damage/proof component** with `0x7BA630(entity)`.
   `0x7BA630` does a component lookup by the hash `0x291DD2F1` (a vtable call with that constant). It returns the
   component or null.
2. It tail-calls `0x5BF2BC0(component, proofMask, enabled)`.
3. `0x5BF2BC0` converts the 8-bit public `proofMask` into internal proof bits:
   - It loads the 8-dword table at `0x61780b0` and, with SIMD (`vpmovzxbd`/`vpand`/`vpcmpeqd`), computes an 8-bit
     `mask` where `mask bit i = (proofMask & table[i]) == table[i]` (i.e. "proofMask covers group i").
   - The table: `[0x08102040, 0x01800204, 0xc2b20000, 0xbfc6d3f3, 0x18, 0x17, 0x13, 0x12]`.
   - It then issues 11 calls to `0x3DD960(component, internalType, value)`, one per internal proof bit.
4. `0x3DD960(component, internalType, 0or1)` is the single-bit setter:
   ```
   r10 = [comp+0x10]
   btr  r10, internalType          ; clear the bit
   or   r10, (1<<internalType)*value
   [comp+0x10] = r10
   ```
   So the **packed proof dword lives at `[damageComponent + 0x10]`**, one bit per internal proof type (12 bits).

### GET: `0x3C0A600` → `0x3C2FCA0`

`0x3C2FCA0` resolves the same component and reads `[comp+0x10]`, then bit-permutes the 12 internal bits into the
returned `uint` bitmask. The returned value is the public proof mask (the inverse of the SET conversion).

## The internal bit mapping (from the SET body)

`0x5BF2BC0` sets these internal bits (value = 0 or 1) from the public `mask`:

| Internal type | Value |
|---|---|
| 0 | NOT (mask bit 0) |
| 1 | mask bit 5 |
| 2 | mask bit 3 |
| 3 | mask bit 2 |
| 6 | mask bit 4 |
| 8 | always 1 (constant) |
| 9 | mask bit 0 |
| 10 | enabled |
| 11 | mask bit 6 |

This is the game's internal encoding. It confirms the public `proofMask` is a bitmask and that the game converts
it to 12 internal bits — but the internal layout is an implementation detail. What LuzMenu needs is the **public**
bit→damage-type order.

## The open question: which public bit = which damage type?

The public `proofMask` is 8 bits. The semantic order (bit 0 = bullets? bit 1 = fire? ...) is **not determinable
offline**:

- The public web data (fivem.net, rage.mp) documents the **GTA V 8-boolean** signature
  (`bulletProof, fireProof, explosionProof, collisionProof, meleeProof, steamProof, p7, drownProof`). That is a
  *different API* than this build's `(int, bool)`, so per README rule 1 it cannot be used as evidence.
- The well-documented GTA V order is the working **hypothesis**:
  `bit0=bullet, bit1=fire, bit2=explosion, bit3=collision, bit4=melee, bit5=steam, bit6=p7, bit7=drown`.

The six types LuzMenu's "Schutz vor" page needs, with the hypothesised `proofMask` value:

| LuzMenu toggle | Hypothesised proofMask |
|---|---|
| Kugeln (bullets) | `1` |
| Feuer (fire) | `2` |
| Explosionen (explosions) | `4` |
| Stürze (falls) | `8` (collision) |
| Nahkampf (melee) | `16` |
| Ertrinken (drowning) | `128` |

This must be confirmed in game (T0004 reads the real layout; T0005 maps each bit to a damage type).
