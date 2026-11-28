# Round 12b: the avatar/mob decompiles — retractions + the REAL validations (2026-11-01)

Batch: re/cur/avatar-mob-decompile.c (460 KB, 13 functions). The decompiles forced three
honest retractions of round-12's pattern-scan interpretations, and delivered two DECISIVE
semantic validations that are far stronger than the retracted statistics.

## RETRACTIONS (pattern scans are leads, not proof — decompile first)

1. **FUN_180002c40 is NOT the CreatureFlag walker** — it is an ATOMIC BITMAP ALLOCATOR:
   LOCK/UNLOCK dword scans, find-first-free-bit loop testing bits 0..31 IN ORDER, then
   `*p |= 1 << bit`. The "enum-order walk" was sequential bit-scanning; the `test al,8` line
   existed but my display filter dropped it (8 not in my flag set). The powers-of-two sequence
   matches ANY bit scanner.
2. **FUN_1800881e0 is NOT the ability-record setter** — it is a TEXT-FORMAT PARSER:
   `switch(*param_2)` case 0x4c ('L') checking "LIST", then 'I','N','F','O' ("INFO"), reading
   4-byte tags through a callback. The "ability values" were CHARACTERS: 83='S', 84='T',
   105='i', 109='m', 115='s', 32=' '.
3. **FUN_1802fad70 is NOT a 13-flag creature function** — a UI/widget state machine
   (single-bit & 1 tests at +0x190b8b/+0x190b89, widget-region address).
Consequence: the raw flag-value statistics (add 32 x1084 sites etc.) are mostly generic
constants and are DOWNGRADED to "plausible". The round-12 ledger is amended accordingly.

## VALIDATION 1: FUN_1801616a0 (21 KB, 5242 lines) — the creature movement/ability machine

**The flags dword: entity record +0x98** (matches the raw-scan offsets [r13+0x98] AtWall,
[r13+0x99] InLava):
```
[ent+0x98] & 2     -> InWater (with the SailBoat ability branch!)
[ent+0x98] & 4     -> AtWall  -> gates a climb-speed float at ent+0x60 (CLIMBING)
[ent+0x98] & 0x80  -> InLava  -> gates a timer at ent+0xd4 (LAVA DAMAGE TIMER)
[ent+0x99] & 1     -> bit 8 = 0x100 = AtSpecialWall
[ent+0x98] & 8     -> Omega extension bit (2019 has a gap at 8)
```

**The ability field: entity record +0xa8 (u16)** (and +0xb0 on the second creature record):
- `*(short*)(ent+0xa8) == 0x79 (121 SailBoat)` together with the InWater test — the 2019
  `ability == AbilitySailBoat` + `flags & InWater` pattern
- `*(short*)(a+0xb0) == 0x78 (120 HangGlide) && *(short*)(b+0xa8) != 0x78` — the 2019
  HangGlide state comparison between two creatures — THE MOVEMENT TRIO FOUND (120/121;
  Climb 122 not in this function's visible cases)
- `(short)uVar26 != 0x37 (55 Smash)`, `sVar37 == 0x46 (70 HornCharge) || == 0x94 (148 RockFist)
  || == 0xa9 (169, Omega ext)`
- **the ability bitmask 0x1e04c0 over values < 21** = bits {6, 7, 10, 18, 19, 20} =
  {Perforate, RightStab, ShieldAttack, Ambush, LeftDaggerPierce, RightDaggerPierce} — the
  2019 rogue/attack set (17 stays unknown, matching 2019's own gap)

**the giant ability switch** — cases mapping 1:1 onto the 2019 Ability enum:
```
8 LeftStab, 21 Kick, 23 Shoot, 26 Salvo, 27 ThrowBoomerang, 24/25 (gap/ChargedShot),
37 (gap), 49 (gap)/50 Intercept, 53 (gap), 55 Smash, 58-63 (gaps), 60 Crush, 64 Swirl,
65 (gap), 69 (gap), 74 (gap), 82 (gap), 83 Float, 84 Drink, 85 Eat, 96 (gap)/97 FireExplosion,
104 FireBeam, 105 FireRay, 106 (gap), 107 WaterRay, 116 (gap), 126 (gap), 128 CarryCreature,
129 ThrowCreature, 130 RestHeal, 134 HealingStream, 135 (gap), 136 FireBreath, 137 (gap),
139 (gap), 147 RockFistCharge, 148 RockFist, 149 HeroicShout, 155/158/159 (Omega/2019 gaps),
161 (Omega ext), 169/170-174 (Omega extensions), 177+ (Omega)
```
25+ EXACT 2019 values with the same gaps (17, 49, 53, 56, 61-63, 65, 69, 82, 96, 116, 123,
126...) — the value space IS the 2019 enum, extended by Omega (155?, 161, 169, 174, 177...).

## VALIDATION 2: FUN_1801e6b00 — the entity-array initializer (Appearance CONFIRMED)

A loop with stride **0x3788 (14,216 B per entity record)** initializing each record:
`*(u16*)(rec+0) = 0x100`, then the appearance block — the .rdata constant vectors
(_DAT_1804e19b0, {1.0, 6.0} = the handsPosition family, 0.5, {0.9575 x4}, -59.0 double,
1.0 x4) written at record+0xc..+0x68. The .rdata appearance table 0x1804f0250-0x1804f0340
(handsPosition (6,0,0), feetPosition (3,1,-10.5), feetScale 0.98 twice, chestPosition
(0,0,-5), headScale 1.01) IS the 2019 Appearance() init set, verbatim (Creature.h:285-304:
headScale 1.01, feetScale 0.98, chestPosition (0,0,-5), handsPosition (6,0,0),
feetPosition (3,1,-10.5)).

## The corrected ledger for avatar/mob

- CreatureFlag: PLAUSIBLE->VALIDATED for bits {2 InWater, 4 AtWall, 0x80 InLava, 0x100
  AtSpecialWall} at entity+0x98 via FUN_1801616a0 (the rest of the enum: plausible, unvalidated)
- Ability: VALIDATED — the +0xa8 u16 ability field with 25+ exact 2019 enum values, the same
  gap structure, and Omega extensions >= 155
- Appearance: VALIDATED — the verbatim init table + the 0x3788-stride entity initializer
- Entity record size: 14,216 B (0x3788) — a new layout fact for the emu/clone work
- The three misreads recorded above — the method lesson: pattern scans produce LEADS;
  only decompile/hand-read semantics count as confirmation

Evidence: re/cur/avatar-mob-decompile.c (FUN_1801616a0 cases at lines 3693-4750,
FUN_1801e6b00 init loop, FUN_180002c40 allocator, FUN_1800881e0 parser); the corrected
2019 enums in .opencode-findings/avatar-mob-round12.md; tools/cases_1616a0.py,
peek_1616a0.py, peek_avatar_decomp.py.
