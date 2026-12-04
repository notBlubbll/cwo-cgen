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
* **Which value is hashed — CONFIRMED (2026-12-04).** The gate hashes `[rsp + 0x138]`, written at `0x1803cde8b` from `lea ebp,[rdx + 4]` (`0x1803cde57`). The slot is rewritten at `0x1803d4bcf`, after the gate has read it. The closure `FUN_180147740` passes the **body** seed as `param_2`. So the coin is `appearance_hash(body_seed + 4) & 1 == 1` (angry), not a detail seed and not salt `8`. The bit is `== 1`, not `== 0`: `cmove` keeps the requested expression when the bit is clear, and the default is ANGRY. That is Wollay's `if (fastRand(seed++) % 2)`.
* **Oracle, not the disassembly alone.** Whole-head comparisons cannot see the brow under skin/nose/ear changes. In the painter's own argument order (3rd arg = face depth `y`, 4th = vertical `z`; index `(dimY*z + y)*dimX + x`) the brow painter writes **four voxels per brow for every expression that reaches it** — a blend at the outer x, solids at centre and inner — plus an angry-only voxel one below the outer blend. Comparing that slot between a neutral head and an angry-requested head of the same seeds: race 10, 220 body seeds, symmetric difference **0** against `{ b : lane(b, 4) & 1 == 1 }` (119/220). A second sample of 200 was also 0. Stepping the body seed flipped the result 34/80 times, exactly as often as the predicate; stepping the detail seed flipped it 0/80. Race 11 matches the same predicate on every seed whose brow row is still visible (171/220, and 156/200 on a second sample); the rest are overwritten by the female hair painter and are unobservable, not a different gate. The earlier `lane(detail, 8) & 1` claim stays withdrawn — it scored at chance. (The full voxel geometry — formulas, the yoff table `DAT_18052ed78 = {1,3,3}`, the `(requested & 0xFB) == 1` skip, the `x 0.75` colour — is in `cwo-cgen-undead-brow-voxels-2026-12-04.md` and was re-verified against the bytes by the lead.)
* Account of the failed whole-head runs: `CWO\.opencode-findings\cwo-cgen-undead-angry-unconfirmed-2026-12-04.md`. The confirming measurement: `CWO\.opencode-findings\cwo-cgen-undead-angry-final-2026-12-04.md`.

### The hand port (`creaturegen/painters/head.cpp`)

The generic bits are still there, and they are still **not** Wollay's rule:

```cpp
int expression = (expressionOverride >= 0) ? expressionOverride : (lane(seed, 0x16) & 1);
cfg.expression = (lane(seed, 0x18) & 3);
```

`lane(seed, 0x16)` / `lane(seed, 0x18)` remain the port's own expression bits, applied to every species. The undead rule is a separate gate, `undeadAngryBrows_025` in `head.h`, called from `HeadPainter::paint`. It forces that expression to ANGRY (`2`) only for races 10–11, only when the requested expression (`variant`) is neutral, and only when `lane(body, 4) & 1 == 1`. The brow **voxels** are now drawn too (`paintUndeadBrows025` in `head.cpp`): four per brow, both sides always, with the binary's blend/solid formulas; the box-relative placement is a documented adaptation because the port's head box is its own, not the binary's `(5,6,uVar24,8,9)`.

### Analysis

| Aspect | Wollay | Real 0.2.5 binary | Hand port |
|--------|--------|-------------------|-----------|
| Random function | `fastRand(seed++)` | `appearance_hash(body_seed + 4)` — **confirmed**, symmetric difference 0 | `lane(body, 4)` in `undeadAngryBrows_025` — **matches** |
| Probability | `% 2` = 50% | `& 1 == 1` — 119/220 on the confirming sample | same bit |
| `expression == NEUTRAL` | yes | yes — `param_6 != 0` override | yes — the gate returns false unless `expression == 0` |
| Undead-only | yes | yes — the code lives in the Undead painter | yes — races 10–11 only |

**STATUS: CONFIRMED IN BINARY AND MATCHES. The seed is the body seed, salt 4, angry when the low bit is 1. Implemented in `undeadAngryBrows_025` (`head.h`), applied from `HeadPainter::paint` only for undead races and only for a neutral request — and now also drawn: `paintUndeadBrows025` writes the four voxels per brow with the binary's formulas (verified byte-exact against the disassembly; the placement is a documented box-relative adaptation).**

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
    if (race <= 5) {                          // dwarf (4,5): VERIFIED rule (see above)
        // bald exactly on branch B: the (d+9)&3 test fails, then the (d+10)&1 coin lands on 0.
        return female || ((lane(detail, 9) & 3) == 0) || ((lane(detail, 10) & 1) != 0);
    }
    return true;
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

### Evidence from the real 0.2.5 binary — CONFIRMED IN BINARY (predicate settled 2026-12-04)

The dwarf head painter `FUN_180400400` (RVA `0x400400`) has a three-way gate. The raw disassembly of the branch that leads to the hair call is at `0x1804026c5..0x180402901`. With `d` = the detail seed:

| Condition (evaluated in this order) | Painter called | Hair seed | What the head looks like |
|---|---|---|---|
| `(appearance_hash(d + 9) & 3) == 0` | `FUN_1803c4670` (hair) | `d + 10` | full head of hair |
| otherwise, if `(appearance_hash(d + 10) & 1) == 0` | `FUN_1803c4670` (hair) | `d + 11` | **bald** |
| otherwise (the bit is 1) | `FUN_1803d91a0` | `d + 12` | a small tuft ("goblin haircut") |

The `% 2` in Wollay's snippet is the second test. His `goblinHair()` is most likely the third row: it is the branch that does not use the ordinary hair painter.

Which of the three outcomes is bald was settled against the oracle (real DLL via RVA `0x145690`, race `#4`, 400 `detail_seed` values, `body_seed` fixed), by looking at the shape of the head rather than its colours:

* **Second row (150 seeds):** every one has a flat top slab of exactly 26 voxels in one fixed skin colour. There are no exceptions. This is the bald head.
* **First row (99 seeds):** the top slab is a 44-voxel cap whose colour depends on the seed. This is hair.
* **Third row (151 seeds):** the top slab is only 1 to 30 voxels, in a seed-dependent colour. This is the tuft, not a bald head.

So a male dwarf is bald exactly when `(appearance_hash(d + 9) & 3) != 0` **and** `(appearance_hash(d + 10) & 1) == 0`: **150 of 400 seeds (37.5 %)**. The other 62.5 % have hair: 99 a full head and 151 the tuft.

Females (`#5`) bypass the gate: 0 of 400 are bald. Bald status does not change with `body_seed`.

**Correction of the 2026-12-03 figure.** An earlier version of this section reported 188/400 (47 %) bald and "exact predicate not identified". That count came from a classifier which called a head bald whenever its top slab was skin-coloured. 38 of the tuft heads end in a skin-coloured cap *above* the tuft and were counted as bald by mistake. The 47 % figure and the statement that no predicate could be found are both withdrawn. The rate is 37.5 %, not the 50 % implied by Wollay's comment "half of dwarf men", at least in 0.2.5.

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

This function only picks a hairstyle; it is not a baldness check, and `style.style = h2 % 3` is not known to correspond to Wollay's `goblinHair()`.

**The dwarf gate was added on 2026-12-04.** `hasHair_025(race, detail)` in `head.h` now returns, for dwarves, `female || (lane(detail, 9) & 3) == 0 || (lane(detail, 10) & 1) != 0`, which is the second row of the table above negated. The compiled gate was compared with the oracle over the same 400 seeds: the set of bald dwarf males is **identical** (150/400, symmetric difference 0), and dwarf females always have hair (400/400).

What the port still does **not** reproduce for dwarves: the *shape* of the hair. The binary has two different looks for a dwarf who is not bald (a full head, and the tuft drawn by `FUN_1803d91a0`), chosen by the first test. The port always draws its own hair style, seeded from `body + 0xea`. So it now agrees with the game about *whether* a dwarf is bald, but not about *what hair* he has.

### Analysis

| Aspect | Wollay | Real 0.2.5 binary | Hand port (as of 2026-12-04) |
|--------|--------|-------------------|------------------------------|
| Probability | `% 2` = 50% | 150/400 = 37.5 % bald (the `% 2` test is taken only when `(hash(d+9) & 3) != 0`) | same rule — 150/400, exact set match |
| Predicate | `fastRand(seed) % 2` | bald iff `(hash(d+9) & 3) != 0` **and** `(hash(d+10) & 1) == 0` | same rule — matches |
| Females | hair always (Wollay's snippet is in a male-only branch) | 0/400 bald | hair always (400/400) |
| Hair type | `goblinHair()` | second painter `FUN_1803d91a0` (small tuft) — **likely** `goblinHair()`, not proven | **not reproduced** — the port draws one hair style for both non-bald outcomes |
| Gradient | `setGradient(hairColor1, z - 4, …)` | not checked | **unverified** |

**STATUS: CONFIRMED IN BINARY. The port's baldness gate now MATCHES the binary (added 2026-12-04; exact over 400 seeds). The port does not reproduce the game's two different dwarf hair styles, and its hair colour/style seed is UNVERIFIED.**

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
| `fastRand(seed++)` corresponds to `appearance_hash(seed + salt)` with **known** offsets | **Partly.** For the undead angry rule the offset is `+4` on the **body** seed (confirmed 2026-12-04; an earlier `detail + 8` claim is withdrawn). For human baldness it is `+7` on the detail seed. For most other uses in the port the offsets come from the 0.2.1-era lambdas and have not been re-checked on 0.2.5. |

Wollay's `seed++` means each call consumes the next seed value. In the binary the same effect is obtained by adding a per-feature salt, but the salts used by 0.2.5 are not all known yet.

---

## Species-Specific Logic Summary

| Species | Feature | Wollay | Real 0.2.5 binary | Hand port (2026-12-03) |
|---------|---------|--------|-------------------|-------------------------|
| Undead | Angry expression in neutral mood | `fastRand(seed) % 2` | `lane(body, 4) & 1 == 1`, neutral only — **confirmed** (sd 0; detail seed does not flip it) | same rule in `undeadAngryBrows_025`, plus the brow voxels in `paintUndeadBrows025` — **matches** |
| Human male | Bald | `fastRand(seed) % 10` → 10% | `lane(detail, 7) % 10 == 0` — 42/400, **confirmed** | same rule in `hasHair_025` — **matches** |
| Elf male | Bald | not mentioned by Wollay | same as human male — **confirmed by oracle** | same rule in `hasHair_025` — **matches** |
| Dwarf male | Bald | `fastRand(seed) % 2` → 50% | 150/400 (37.5%) - bald iff `(hash(d+9) & 3) != 0` **and** `(hash(d+10) & 1) == 0` - **confirmed** | same rule - **matches** (exact over 400 seeds) |
| Dwarf male | Goblin haircut | `goblinHair()` | painter `FUN_1803d91a0` draws a small tuft - **likely** `goblinHair()`, not proven | **not reproduced** - one hair style for both non-bald outcomes |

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
| 1. Undead angry faces (50%) | **Confirmed** — `lane(body, 4) & 1 == 1`, neutral only, undead painter only | **Implemented** — the gate in `undeadAngryBrows_025` plus the brow voxels in `paintUndeadBrows025` (added 2026-12-04) |
| 2. Human male baldness (10%) | **Confirmed** — `lane(detail, 7) % 10 == 0` | **Implemented** — same rule in `hasHair_025` (added 2026-12-03); hair seed and bald head shape unverified |
| 3. Dwarf male baldness (50%) | **Confirmed** - 150/400 (37.5%); bald iff `(hash(d+9) & 3) != 0` **and** `(hash(d+10) & 1) == 0` | **Baldness gate implemented** (2026-12-04, exact); the two non-bald hair styles are **not reproduced** |

So Wollay's three snippets are all real rules of the game binary. The 2026-11-28 revision of this document called them "verified" against our port when the port implemented none of them; that claim was retracted. All three gates are now implemented and match the binary, and the undead port draws the real brow voxels as well (formulas verified; placement adapted to the port's head box). What remains approximate in the undead head is the port's own structure/face geometry and the feature-voxel colours (`hash%300+30` on `body+1/+2/+3`, and the `param_6 == 2` force `{300, 30, 30}` — both verified in the binary, no port hook yet). The dwarf head painter also has two non-bald hairstyles in the binary (`FUN_1803c4670` called from `FUN_180400400` at `0x180402809`); the port still has no dwarf-specific hair styles.

## 12. Eye colour rows (2026-12-04)

**CONFIRMED IN BINARY.** The eye painter `FUN_1803cb370` takes its colour from a float3 the head painters build:

| Races | Painter | Seed rolled | Formula |
|---|---|---|---|
| 0–3 (elf/human; the closure dispatch sends species 0–3 to `FUN_180146220` → `FUN_1803c86b0`) | `FUN_1803c86b0` | **body** (`rdx` = arg2, from the closure call at `0x1801463cb`) | `{hash(body+k) % 240 + 10}`, k = 0,1,2 (`0x1803c8728..0x1803c876c`; handed to the eye painter via `&rsp+0x120` at `0x1803ca903`, calls `0x1803ca92c`/`0x1803ca96f`) |
| 4–5 (dwarf `FUN_1801471e0` → `FUN_180400400`) | `FUN_180400400` | **detail** (`r14d` = arg3, `mov r14d, r8d` at `0x180400470`) | same idiom at `0x180400562..0x1804005a4`, colour A at `&rsp+0x280` (`0x180403386..0x1804033a1`) |

**In the port:** `getEyeColor(race, body, detail)` implements both rows; other races keep the port's own formula (their painters carry the same idiom in the decompile corpus but those sites were not re-disassembled). `cfg.color` was previously computed and dropped — `paintEye` now paints the eye with it instead of the invented white; the pupil stays the port's own because the binary's eye/pupil split is not decoded. Verified byte-exact by an independent checker over races 0–5 (`re\check_eye_colour_port.py`, 6/6 rows).

Also verified but NOT ported (no port hook exists): the dwarf/undead `param_6 == 2` colour forces (`{300,30,30}` for undead feature voxels on `body+1/+2/+3`, `200` for the dwarf eye wedge colour B), and the `{1.2, 0.5}` vector is a **skin multiply** feeding the eye-wedge colour B — not a hair blend, as an earlier note claimed. See `.opencode-findings/cwo-cgen-feature-colours-2026-12-04.md`.

The hash function itself is confirmed. What remains open is the set of seed offsets the 0.2.5 painters use, and the dwarf predicate. A disassembly note in `creaturegen/painters/head.h` (lines 102–107) reports that the Dwarf painter's gate is around `hash(detail + 9) & 3` and `hash(detail + 10) & 1` near its single hair call (`0x180402809`); no simple predicate on those two values reproduced the oracle's bald set there either (best symmetric difference 43/400).

---

*Re-audited 2026-12-03 against the real 0.2.5 binary (oracle calls to RVA `0x145690`, Ghidra decompiles of `0x3CDCB0`, `0x3CC960`, `0x3C86B0`, `0x400400`) and against the current `creaturegen/painters/head.cpp`. Line numbers for `head.cpp` were correct on that date; `prng.h` was being edited by another work stream at the same time, so its line numbers may have moved.*
*Original claim of verification: 2026-11-28 (retracted — see above).*
*Binary: cubeworld-avx2.dll (SHA256: 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label)*
