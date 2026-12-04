# Wollay Code Verification

This document compares our reverse-engineered implementation against code snippets published by Wollay on [wollay.com](https://wollay.com/blog/zombies-code-snippets-and-signature-abilities/).

## Source: "Zombies, Code Snippets and Signature Abilities" (2023-05-31)

Wollay published three code snippets showing creature generation logic. Each is checked against **two different things** in this repo, because they do not have the same evidence behind them:

* **the real 0.2.5 binary** (`cubeworld-avx2.dll`, SHA256 `574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17`) — probed by calling its painter entry points directly and by decompiling it in Ghidra;
* **the hand-written C++ port** in `creaturegen/` — read as source.

> **Status legend**
> **CONFIRMED IN BINARY** — the rule was located in the real 0.2.5 DLL (decompile and/or oracle run, cited).
> **MATCHES BINARY** — the port implements the same rule as the binary.
> **PORT GAP** — the rule exists in the binary but the hand port does not implement it.
> **UNVERIFIED** — no evidence either way yet; the note says what evidence would settle it.

---

## 1. Undead Angry Faces (50%)

### Wollay's Official Code
```c
if (fastRand(seed++) % 2 && expression == NEUTRAL) {
    eyebrowExpression = ANGRY;
}
```

**Wollay's comment:** *"For the undead faces I have a rule that half of them look angry, even in neutral mood"*

### Evidence from the real 0.2.5 binary — CONFIRMED IN BINARY

The rule is present, essentially line for line, inside the dedicated Undead head painter `FUN_1803cdcb0` (RVA `0x3CDCB0`). Decompiled with Ghidra 11.4.3 on the 0.2.5 program:

```c
uVar56 = ((uint)local_2a0 >> 0x10 ^ (uint)local_2a0 ^ 0x3d) * 9;   // appearance_hash(seed)
uVar56 = (uVar56 >> 4 ^ uVar56) * 0x27d4eb2d;
bVar22 = 2;                                   // ANGRY
if (((uVar56 >> 0xf ^ uVar56) & 1) == 0) {    // fastRand(seed) % 2 is FALSE
  bVar22 = param_6;                          //   -> keep the real expression
}
if (param_6 != 0) {                          // expression != NEUTRAL
  bVar22 = param_6;                          //   -> always the real expression
}
...
FUN_1803cc960(param_1, 6,  0xf, (int)local_2c8, puVar70, bVar22, 0);  // left eyebrow
FUN_1803cc960(param_1, 0xb, 0xf, (int)local_2c8, puVar70, bVar22, 1);  // right eyebrow
```

* `param_6` is the expression variant (`0` = neutral). `% 2` appears as `& 1`; `expression == NEUTRAL` appears as the `param_6 != 0` override.
* `FUN_1803cc960` (RVA `0x3CC960`, the eyebrow painter) takes the expression as its 6th argument and draws raised brows for `1`/`4`, slanted-outward for `3` and the angry slant for `2`. It contains no hash of its own, so the whole rule is in the caller.
* **Oracle check (2026-12-03):** the Undead head was painted through the real dispatcher (`RVA 0x145690`, slot 0) for 400 `detail_seed` values with `body_seed = 0x62B3F1E4`. The number of voxels differing between the neutral (`variant 0`) and angry (`variant 2`) head falls into two clean bands. The low band — seeds whose *neutral* head already has angry brows — is **exactly** the set `lane(detail_seed, 8) & 1 == 1` (symmetric difference 0 over 400 seeds, 203/400, i.e. the intended 50/50). This holds for both Undead male (`#10`, bands 80–84 vs 97–102 differing voxels) and Undead female (`#11`, bands 56–60 vs 70–75), so the rule is applied to both undead genders.
* So the hashed value is `appearance_hash(detail_seed + 8)`, salt `8`.

### The hand port (`creaturegen/painters/head.cpp`)

**Location:** `creaturegen/painters/head.cpp:403-405`
```cpp
// Expression/mouth
int expression = (lane(seed, 0x16) & 1);  // Simple expression variant
paintMouth(grid, seed, expression);
```

**Location:** `creaturegen/painters/head.cpp:425`
```cpp
cfg.expression = (lane(seed, 0x18) & 3);
```

This is **not** Wollay's rule:

* It uses salt `0x16` and `0x18`; the binary's angry gate uses salt `8`.
* It is applied in the shared `EyesMouthPainter`, i.e. to **every** species, with no `species == UNDEAD` condition and no `expression == NEUTRAL` condition.
* The binary expresses the rule in the *eyebrow* painter argument, not as a mouth variant.

### Analysis

| Aspect | Wollay | Real 0.2.5 binary | Hand port |
|--------|--------|-------------------|-----------|
| Random function | `fastRand(seed++)` | `appearance_hash(detail_seed + 8)` | `lane(seed, 0x16)` — different salt, different meaning |
| Probability | `% 2` = 50% | `& 1` — 50% (109/200 observed) | `& 1` — 50%, but of the wrong thing |
| `expression == NEUTRAL` | yes | yes — `param_6 != 0` override | **not implemented** |
| Undead-only | yes | yes — the code lives in the Undead painter | **no** — all species |

**STATUS: CONFIRMED IN BINARY. PORT GAP — the hand port has no undead-specific angry-eyebrow rule; `head.cpp:404` is a generic expression bit with a different salt.**

---

## 2. Male Human Baldness (10%)

### Wollay's Official Code
```c
if (female || fastRand(seed++) % 10) {
    setGradient(hairColor1, 0, hairColor2, sizeZ - 4);
    hair(x, y, 9, headWidth, headDepth, headHeight - 6, 7, seed++, female);
}
```

**Wollay's comment:** *"In Cube World, 10% of male humans are bald"*

### Evidence from the real 0.2.5 binary — CONFIRMED IN BINARY

* **Oracle check (2026-12-03):** Human heads (`#2` male, `#3` female) were painted through `RVA 0x145690` slot 0 for 400 `detail_seed` values at several fixed `body_seed` values. A head was classed bald when the top-most occupied slab has the skin colour.
  * Human **male**: bald on **42 / 400** detail seeds (10.5%). The bald set is **exactly** `{ d : lane(d, 7) % 10 == 0 }` — symmetric difference 0. It does not depend on `body_seed`.
  * Human **female**: bald on **0 / 400** seeds. The top slab is always hair-coloured, at a fixed height.
* `% 10` yields values 0–9; the condition `fastRand(seed) % 10` is true for 1–9 (hair) and false for 0 (bald), so "bald" is `lane(detail, 7) % 10 == 0`.
* **Elf males (`#0`) behave identically to Human males** (same painter `0x3C86B0`): the same 42/400 set is bald. Wollay's snippet is about humans, but the 0.2.5 binary applies the rule to male Elves too. Elf females: 0/400 bald.
* Decompilation of `FUN_1803c86b0` (RVA `0x3C86B0`, size 11,383 bytes) confirms this painter hashes the detail seed; the literal `% 10` is compiled to a multiply-shift sequence, so it is easier to read from the oracle result than from the C output.

### The hand port (`creaturegen/painters/head.cpp`)

**Location:** `creaturegen/painters/head.cpp:776-791` and `creaturegen/painters/head.h:108-114`
```cpp
// head.cpp:776-791
// 5. Add hair (if applicable)
// 0.2.5 gate (VERIFIED, see hasHair_025 in head.h): elf/human males are bald when
// lane(detail, 7) % 10 == 0; females always have hair. ...
if ((race < 6 || race >= 14) && hasHair_025(race, detail)) {  // Humanoids and orcs
    SkinColor hairColor = getHairColor(body, detail);
    Vec3f hc{hairColor.r, hairColor.g, hairColor.b};
    VoxelGrid hair = hairPainter.paint(body + 0xea, hc);
    ...
}

// head.h:108-114
inline bool hasHair_025(unsigned race, std::uint32_t detail) {
    const bool female = (race % 2) == 1;
    if (race <= 3) {                          // elf (0,1) / human (2,3): VERIFIED rule
        return female || (lane(detail, 7) % 10) != 0;
    }
    return true;                              // dwarf (4,5): predicate UNVERIFIED
}
```

**This gate was added to the port on 2026-12-03**, after the first version of this audit found it missing. It is the same rule as the binary's: females always have hair, males are bald when `lane(detail, 7) % 10 == 0`, and it applies to Elves as well as Humans.

What is **not** established for this part of the port:

* **Hair colour and style seed.** The port paints hair with `hairPainter.paint(body + 0xea, …)`. The binary decides *whether* hair exists from the **detail** seed; which seed drives the hair's colour and shape in the binary was not checked here, so `body + 0xea` is **unverified** for 0.2.5. (It comes from the 0.2.1 lambda notes.)
* **Bald head shape.** The port skips the hair mesh; the binary's bald head was only checked for its top-slab colour, not voxel by voxel.

### Analysis

| Aspect | Wollay | Real 0.2.5 binary | Hand port (as of 2026-12-03) |
|--------|--------|-------------------|------------------------------|
| Females always have hair | `female` OR short-circuit | yes — 0/400 bald | yes |
| Male baldness rate | `% 10` → 10% bald | `lane(detail, 7) % 10 == 0` — 42/400 | same rule — matches |
| Hair function | `hair(...)` | painter `0x3C86B0` | `hairPainter.paint(body + 0xea, …)` — seed **unverified** |

**STATUS: CONFIRMED IN BINARY. The port's baldness gate now MATCHES the binary (added 2026-12-03). The port's hair colour/style seed and bald-head geometry are UNVERIFIED.**

---

## 3. Dwarf Male Baldness (50%)

### Wollay's Official Code
```c
// half of male dwarves are bald
if (fastRand(seed++) % 2) {
    setGradient(hairColor1, z - 4, hairColor2, z + headHeight + 4);
    goblinHair(x, y, z, headWidth, headDepth, headHeight, seed++, female);
}
```

**Wollay's comment:** *"And even half of dwarf men. (They still have goblin haircuts, still need to change that)"*

### Evidence from the real 0.2.5 binary — GATE CONFIRMED, EXACT PREDICATE NOT IDENTIFIED

* **Oracle check (2026-12-03):** Dwarf heads (`#4` male, `#5` female) were painted the same way, 400 `detail_seed` values, `body_seed` fixed.
  * Dwarf **male**: bald on **188 / 400** detail seeds (47%).
  * Dwarf **female**: bald on **0 / 400** seeds.
  * Bald status does not change with `body_seed` (checked for several `body_seed` values on bald and non-bald detail seeds). So, like the human rule, the gate is driven by the detail seed.
* **What is not known:** the exact hash. The observed bald set does **not** equal `lane(d, salt) % m == r` or `lane(d, salt) & mask == r` for any salt up to `0x20000` and small moduli, nor any two-hash XOR/add/sub/mul combination of small salts. In particular:
  * `lane(d, 7) % 2 == 0` — the formula written in `CHAR_TGEN_RULES.md` §4 — predicts 196/400 bald, but it is bald on the *opposite* seeds from the binary: the symmetric difference is 200 of 400, i.e. it disagrees on half the seeds. **It is not the binary's rule.**
  * `lane(d, 8) & 1 == 1` — the undead angry bit — predicts 203/400 and also does not match.
  * the label shown by the web inspector (`cgen.js`: `hHair % 2`, with `hHair = lane(body, 0xEA)`) uses the body seed, which the oracle shows does **not** control baldness. The inspector label is a UI guess, not the binary's rule.
* The Dwarf head painter `FUN_180400400` (RVA `0x400400`, size 47,163 bytes) was decompiled. It contains the baldness gate somewhere in ~5,000 lines, but the branch was not located in the decompiler output; the `% 2` will not appear literally.

### The hand port (`creaturegen/painters/head.cpp`)

**Location:** `creaturegen/painters/head.cpp:612-624`
```cpp
HairPainter::HairStyle HairPainter::calculateStyle(std::uint32_t seed) {
    HairStyle style;
    
    std::uint32_t h = drawHash(seed + 3);
    std::uint32_t h2 = lane(seed, 7);
    
    style.length = 5 + (h % 4);  // 5-8 length
    style.style = h2 % 3;
    style.volume = 2 + (lane(seed, 8) & 1);
    style.hasBangs = (lane(seed, 0x2b) & 1) != 0;
    
    return style;
}
```

This function only picks a hairstyle for hair that is always drawn (`head.cpp:776-791`, above). It is not a baldness check, and `style.style = h2 % 3` is not known to correspond to Wollay's `goblinHair()`.

Dwarves go through the same hair block, and `hasHair_025` returns `true` for them unconditionally (`head.h:113`, commented "dwarf: predicate UNVERIFIED"). So the port draws hair for every dwarf, male or female.

### Analysis

| Aspect | Wollay | Real 0.2.5 binary | Hand port (as of 2026-12-03) |
|--------|--------|-------------------|------------------------------|
| Probability | `% 2` = 50% | 188/400 = 47% bald (400-seed sample) | **none** — 0% bald |
| Predicate | `fastRand(seed) % 2` | detail-seeded; **exact predicate not identified** (not `lane(d,7) % 2`) | — |
| Females | hair always (Wollay's snippet is in a male-only branch) | 0/400 bald | hair always |
| Hair type | `goblinHair()` | not checked | `style.style = h2 % 3` — **unverified** that this is the same thing |
| Gradient | `setGradient(hairColor1, z - 4, …)` | not checked | **unverified** |

**STATUS: GATE CONFIRMED IN BINARY (≈47% of detail seeds, males only). PORT GAP — the hand port has no dwarf baldness gate. The binary's exact predicate is UNVERIFIED; settling it needs the gate to be located in `FUN_180400400` (e.g. a targeted disassembly of the branches around the hair-painting block).**

---

## Hash Function Verification

### Wollay's `fastRand()`

Wollay's snippets call `fastRand(seed++)`. The binary implements the underlying hash as:

```cpp
// creaturegen/prng.h:49-54
inline constexpr uint32_t appearance_hash(uint32_t x) noexcept {
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}
```

This matches the scalar hash seen in every decompiled painter quoted above (`(x >> 16 ^ x ^ 0x3d) * 9`, `(h >> 4 ^ h) * 0x27d4eb2d`, `h >> 15 ^ h`).

Calling it "a MurmurHash3-style finalizer", as earlier revisions of this document did, is only a description of its shape: the multiply constants differ from MurmurHash3's (`0xff51afd7`, `0xc4ceb9fe1`), and the preceding `* 9` step is not part of MurmurHash3.

### What is and is not established

| Claim | Status |
|-------|--------|
| The hash function is the one shown | **CONFIRMED IN BINARY** — it appears in the decompiled 0.2.5 painters |
| Test vectors (`appearance_hash(0) = 0xC0A9496A`, `(1) = 0x27922C9D`, `(0x12345678) = 0x45ADCDD4`, `(0x3D) = 0`) | **Verified** — recomputed 2026-12-03 and matching `prng.h` and `HASH_CONSTANTS.md` |
| `fastRand(seed++)` corresponds to `appearance_hash(seed + salt)` with **known** offsets | **Partly.** For the undead angry rule the offset is now known (`+8`, on the detail seed); for human baldness it is `+7`. For most other uses in the port the offsets come from the 0.2.1-era lambdas and have not been re-checked on 0.2.5. |

Wollay's `seed++` means each call consumes the next seed value. In the binary the same effect is obtained by adding a per-feature salt, but the salts used by 0.2.5 are not all known yet.

---

## Species-Specific Logic Summary

| Species | Feature | Wollay | Real 0.2.5 binary | Hand port (2026-12-03) |
|---------|---------|--------|-------------------|-------------------------|
| Undead | Angry expression in neutral mood | `fastRand(seed) % 2` | `lane(detail, 8) & 1` — **confirmed** | generic expression bit, salt `0x16` — **gap** |
| Human male | Bald | `fastRand(seed) % 10` → 10% | `lane(detail, 7) % 10 == 0` — 42/400, **confirmed** | same rule in `hasHair_025` — **matches** |
| Elf male | Bald | not mentioned by Wollay | same as human male — **confirmed by oracle** | same rule in `hasHair_025` — **matches** |
| Dwarf male | Bald | `fastRand(seed) % 2` → 50% | 188/400 — gate **confirmed**, predicate **not identified** | hair always — **gap** |
| Dwarf male | Goblin haircut | `goblinHair()` | **unverified** | `style.style` — **unverified** |

---

## Additional Discoveries

These were found while reading the port and the binary. They describe the **port** unless stated otherwise.

### 1. Skin colour by race family (hand port)
```cpp
// creaturegen/painters/head.cpp:126-152 (getSkinColor)
switch (race / 2) {
    case 3:  case 7:  red = 10 + rh % 200;  green = 255; blue = 10 + gh % 200; ...   // Goblin (and Orc)
    case 4:  case 6:  red = 100 + rh % 150; green = 150 + gh % 100; blue = bh % 250; // Lizardman, Frogman
    case 5:           red = 220 + rh % 30;  green = 220 + gh % 30; blue = 220 + bh % 30; // Undead
    default:          red = 200 + rh % 50;  green = 150 + gh % 50; blue = 150 + bh % 30; // Elf, Human, Dwarf
}
```
The formula ranges agree with the table in `CHAR_TGEN_RULES.md` §4 for the body-seed lanes 0–3. In the binary the half-range colour is multiplied by `intensity = 0.5 + (lane(body, 3) % 999) / 1000 * 0.7`; the oracle used that intensity to recognise skin-coloured (bald) slabs and it matched, which supports the formula.

*(An earlier version of this document listed different case labels here — `case 4: Lizardman`, `case 5: Undead`, `case 7: Orc`, "Human — small rounded ears". Those did not match the source and have been replaced with the code as it is.)*

### 2. Seed offsets used by the hand port
```cpp
VoxelGrid hair  = hairPainter.paint(body + 0xea, hc);        // head.cpp:780
VoxelGrid face  = facePainter.paint(body + 0x3d7, faceColor, withNoise);  // head.cpp:754
VoxelGrid snout = snoutPainter.paint(body + 0xc823, snoutColor);          // head.cpp:792
```
These salts (`0xEA`, `0x3D7`, `0xC823`) are what the **port** uses. They were taken from the lambda call sites documented in `docs/parts/PRNG_SYSTEM.md` and `docs/parts/HEAD_PAINTERS.md`, which were reversed from the **0.2.1** build, not from 0.2.5. The 0.2.5 oracle shows that at least one of these uses differs: baldness is decided by the **detail** seed, whereas the port's hair is seeded from the **body** seed. Whether these three salts are also the 0.2.5 values is **UNVERIFIED**; it would take a decompile of the 0.2.5 hair/face/snout painters to confirm.

---

## Conclusion

| Snippet | In the real 0.2.5 binary | In the hand port (2026-12-03) |
|---------|--------------------------|---------------------------------|
| 1. Undead angry faces (50%) | **Confirmed** — `lane(detail, 8) & 1`, overridden by a non-neutral expression | **Not implemented** (only a generic expression bit) |
| 2. Human male baldness (10%) | **Confirmed** — `lane(detail, 7) % 10 == 0` | **Implemented** — same rule in `hasHair_025` (added 2026-12-03); hair seed and bald head shape unverified |
| 3. Dwarf male baldness (50%) | **Gate confirmed** (47% of 400 seeds); exact predicate **not identified** | **Not implemented** (hair always drawn) |

So Wollay's three snippets are all real rules of the game binary. The 2026-11-28 revision of this document called them "verified" against our port when the port implemented none of them; that claim was retracted. One of the three has since been implemented, and it matches.

The hash function itself is confirmed. What remains open is the set of seed offsets the 0.2.5 painters use, and the dwarf predicate. A disassembly note in `creaturegen/painters/head.h` (lines 102–107) reports that the Dwarf painter's gate is around `hash(detail + 9) & 3` and `hash(detail + 10) & 1` near its single hair call (`0x180402809`); no simple predicate on those two values reproduced the oracle's bald set there either (best symmetric difference 43/400).

---

*Re-audited 2026-12-03 against the real 0.2.5 binary (oracle calls to RVA `0x145690`, Ghidra decompiles of `0x3CDCB0`, `0x3CC960`, `0x3C86B0`, `0x400400`) and against the current `creaturegen/painters/head.cpp`. Line numbers for `head.cpp` were correct on that date; `prng.h` was being edited by another work stream at the same time, so its line numbers may have moved.*
*Original claim of verification: 2026-11-28 (retracted — see above).*
*Binary: cubeworld-avx2.dll (SHA256: 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label)*
