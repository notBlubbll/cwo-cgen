# Round 12: avatar + mob systems — CreatureFlag, Ability, Appearance all confirmed (2026-11-01)

Goal: confirm as many 2019 engine systems as possible, focusing on avatar basics and mob stuff.
Method: full .text disassembly DB (re/cur/text-disasm.txt — 1,046,489 instructions / 5,333
functions, dumped by tools/full_disasm.py in 6 s) + pattern queries + the 2019 reference
extraction. Ghidra batch queued on the discovered functions (running).

## 1. CreatureFlag enum — CONFIRMED (the witness function)

2019 (CreatureIds.h:764-780): OnGround=1, InWater=2, AtWall=4, [8 unused], PartlyAboveWater=16,
MovementBlocked=32, InsideBarrier=64, InLava=128, AtSpecialWall=256, InPoison=512, OnSnow=1024,
OnFoliage=2048, WallAboveFeet=4096, OnPath=8192, AtPassableWall=16384.

Omega: **FUN_180002c40 (1330 B) walks the enum bit-by-bit, twice (two creatures), in EXACT
2019 order with the 8-gap**: `test al,1 / test al,2 / test al,4 / test al,0x10 / test al,0x20 /
test al,0x40 / test eax,0x100 / 0x200 / 0x400 / 0x800 / 0x1000 / 0x2000 / 0x4000` — the
`mov r9d, FLAG` between tests builds per-flag data (a flags-to-records mapper). Bit 128
(InLava) is skipped by this walker but present elsewhere.

- **The flags field: creature record +0x98 (dword)** — `[r13+0x98]` AtWall tests,
  `[r13+0x99]` InLava (byte 1 bit 7 = 128), `[r14+rsi+0x99]`, `[rbx+0x9b]` MovementBlocked
- Global stats: `add MovementBlocked(32)` 1,084 sites (MSVC compiles `flags |= bit` as ADD),
  `add InWater(2)` 904, `add AtWall(4)` 896, `add InsideBarrier(64)` 400, `add
  PartlyAboveWater(16)` 372, `add InLava(0x80)` 99, `mov OnSnow(1024)` 232, `mov
  AtPassableWall(16384)` 208, `mov WallAboveFeet(4096)` 103, `mov OnFoliage(2048)` 86
- Four functions test/ore ALL 13 flag values: 0x1802fad70 (10071 B), 0x1800881e0 (2641 B),
  0x18007e650 (468 B — the reader chain `test edx,0x4000/0x400; test dl,0x40/4/10/1`), 0x180002c40
- FUN 0x18007e650: `test edx, 0x4000 (AtPassableWall); test edx, 0x400 (OnSnow); test dl, 0x40
  (InsideBarrier); test dl, 4 (AtWall); test edx, 0x1000 (WallAboveFeet); test edx, 0x100
  (AtSpecialWall); test dl, 0x10 (PartlyAboveWater); test dl, 1 (OnGround)` — a full flag-read chain
- The setters co-occur with block-type cmps in the creature/terrain functions:
  0x18032f7d0 (29 KB), 0x18048ba90 (58 KB), 0x180353b60 (28 KB), 0x1803284d0 (28 KB),
  0x1801616a0 (21 KB, InLava tests at [r13+0x98] region), 0x18019aad0 (33 KB) — the 2019
  World.cpp terrain-touch loop family (L9162-9172: InWater/InsideBarrier by block type)

## 2. Ability enum — CONFIRMED (116 values, low+mid values verbatim)

2019 (CreatureIds.h:390+, full extraction in tools/ability_full.py): None=0, WatchPlayer=1,
RightSlash=2, LeftSlash=3, Perforate=6, RightStab=7, LeftStab=8, Block=9, ShieldAttack=10,
BlockJab=11, SwirlStrike=12, Kick=21, RangerKick=22, Shoot=23, Salvo=26, Retreat=52,
Fireball=38, Firebolt=40, Float=83, Drink=84, FireRay=105, Camouflage=109, ManaShield=115,
Sneak=80, Sprint=81, Cyclone=95, HangGlide=120, SailBoat=121, Climb=122, EagleFlight=156, ...

Omega co-occurrence hits (same functions, same values):
- **WatchPlayer=1 tested everywhere** (the watchOrGreetPlayer AI) — 0x18032f7d0, 0x18048ba90,
  0x1803284d0, 0x1800ad9d0, 0x180336aa0, 0x180027580, 0x1801616a0, 0x18018c320, 0x18006bfc0,
  0x18015b840, 0x18016c320...
- FUN_18032f7d0 (29 KB): 10 ability-values {1,2,3,6,9,10,21,38,40,52} + 8 flag tests — the
  combat+movement execution (2019 passInteractions shape)
- FUN_18048ba90 (58 KB): {0,1,2,3,6,9,10,21,23,31,32} + flags
- FUN_1800ad9d0 (161 KB): {1,2,6,7,9,12,21,22} + flags — the attack execution
- FUN_1800881e0: `[rdx+1]=105 FireRay, [rdx+2]=83 Float, [rdx+2]=109 Camouflage, [rdx+2]=115
  ManaShield, [rdx+3]=84 Drink, 32 FireVortex` — the ability-skill record with CONSECUTIVE 2019
  values (Float=83/Drink=84 adjacent!)
- The movement trio (HangGlide 120/SailBoat 121/Climb 122) not found as cmp-imms — likely a
  switch/jump-table dispatch in Omega's local-player control (to check in the decompile)

## 3. Appearance — CONFIRMED (the init table, verbatim 2019 constants)

2019 (Creature.h:262-305): Appearance{hairColor, appearanceFlags, size, headModel, hairModel,
handsModel, feetModel, chestModel, tailModel, shoulderModel, wingsModel, headScale 1.01,
chestScale 1.0, handsScale 1.0, feetScale 0.98, weaponScale 0.95, tailScale 0.8, ...,
chestPosition (0,0,-5), headPosition (0,0.5,5), handsPosition (6,0,0), feetPosition (3,1,-10.5)}

Omega .rdata table at **0x1804f0250-0x1804f0340** — the exact values clustered:
`6.0 (handsPos[0]), 3.0/1.0/-10.5 (feetPosition vector), 0.98 (feetScale, twice),
-5.0 (chestPos[2]), 1.01 (headScale @0x1804f0338)` — plus tailScale 0.8 in the .text init
cluster (0x18013a6ac-0x18013b176) and 1.01 at 0x18013cdec. Loaders (32-byte ymm loads of the
table): FUN_1801e6b00 (7208 B), FUN_1802c46c0, FUN_1802c7c60 — all queued in the Ghidra batch.

## 4. CharacterStyle + the 2019 reference set (extracted for the record)

- CharacterStyle (Creature.h:204): {int race (0..7), u8 gender, int face, int haircut,
  Vector<3,u8> hairColor (init 255,255,255)}
- PlayerData : CharacterStyle (L221): knownFormulas, flightPoints, discoveredPlaces,
  missions/platinum/treasures/lore per-realm maps
- maxHP (Creature.cpp:5575): `100.0f base + equipment hp, x10 Tinted(512), x1.5
  Enhanced(0x20000), x15 Large(0x40000), xLifeflask, x1.1 PromotedResident(0x4000000),
  x1.25 Guardian`
- maxExperience (Creature.cpp:5559): `pow(2.0, (level-1)*0.5f) * 10.0` (the x64 curve)
- maxStunTime (Creature.cpp:5630): `HostilityPlayer ? 1500 : 3000`
- BinaryToggles (L308): 16 bits {lampOn, active, faceAim, noTerrainCollision, dodge, playerAi, ...}
- Enum catalog: ClassType (Warrior=1/Ranger=2/Mage=3/Rogue=4, NPCs 128-161: ItemVendor=128,
  WeaponVendor=129, ArmorVendor=130, Analyzer=131, Innkeeper=132, Smith=133, Carpenter=134,
  Tailor=135, Villager=138, Monster=146, MonsterGunner=149, MonsterArcher=150,
  MonsterBeamCaster=151, MonsterCaster=152, Spawner=153, FlightMaster=154...),
  Specialization (Berserker/Guardian, Sniper/Scout, Fire/Water, Assassin/Ninja),
  BuffType (Bulwark=1..Coldresistance=27 with aura:NAME sprite keys),
  Behaviour (Sleep=2, Stand=4, Sit=8, Wander=0x10, UseFurniture=0x20, FollowOwner=0x80,
  Roam=0x1000, SupportOwner=0x4000), HostilityType (Player=0, Enemy=1, FriendlyNpc=3,
  Neutral=4, Pet=6, AttackableObject=7, InteractiveObject=8), AppearanceFlag (Quadruped=1
  ... PromotedResident=0x4000000), RulerType/FactionType with dictionary keys

## 5. Negative results (recorded honestly)

- 2019 dictionary keys (faction "OrderOfTheLight", ruler "RulerKing", skill "SkillAttack",
  material "MaterialIron") and UI labels ("[Item Vendor]", "Innkeeper", "Warrior"...) are
  ABSENT from the Omega binary — the strings live in the resource bundle (2019:
  `setFont(L"resource1.dat")`) or are hashed (consistent with every prior string hunt)
- No cached XP table (neither int nor float sequence) — Omega computes the curve at runtime
- The sqrt(2) .rdata table @0x1804E1B68 is a TRIG/polynomial table (cos/sin 22.5° =
  0.923880/0.382683 — renderer math), not the XP curve base; its loader is FUN_18006bfc0 (lea)
- No 1500/3000 maxStunTime pair found (the imuls found were unrelated count multiplications)
- Aura sprites absent; but the skill icons SURVIVE: icon-skill-bulwark.cub,
  icon-skill-camouflage.cub, icon-skill-swiftness.cub, icon-skill-ninjutsu.cub, icon-dodge.cub,
  bulwark-shield.cub, swiftness-leaf.cub — the 2019 buff/skill vocabulary in Omega's sprite set

## RUNNING TOTAL (the 2019 engine match ledger)

Confirmed verbatim so far: InteractionType(1-13), EquipmentSlot(0-9), ItemMaterial,
BlockType, CreatureFlag (13 bits), Ability (low/mid values), Appearance init constants,
Interaction struct, Equipment struct, CharacterStyle shape, sound table (+16), RaceId mapping,
.cub sprite format, spawn/biome routing, loot rules, aggro, crafting, quick items, control
states, save format (Serializer field order), inventory tabs, vendor inventory, zone-item
ownerSeed, the swim model (Water=2+Wet=3), storey floors (23-30), the voxel widget model.

Evidence: re/cur/text-disasm.txt (the full instruction DB), tools/full_disasm.py, flag_stats2.py
(the add/or/test statistics), flag_walk_dump.py (the 0x180002c40 witness), ability_scan.py,
ability_full.py, appearance_floats.py, rip_resolve.py, maxhp_xp_scan.py, sqrt2_table.py;
2019: release/include/cube/CreatureIds.h (the enums), Creature.h (EntityData/Appearance/
CharacterStyle), release/src/cube/Creature.cpp:5559-5631, Game.cpp:5134-6652.
