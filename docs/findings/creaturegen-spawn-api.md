# creaturegen::generator — the clientside procedural-creature API (build 3f902e96, 2026-11-01)

Decoded from re/cur/cubeworld-avx2.dll via: tools/creaturegen_map.py (73 lambda bodies),
Ghidra headless re/cur/run-lambdas.cmd (DecompileLambdas.java reads re/cur/lambda-map.txt,
+1 callee level), tools/creaturegen_sites.py (vftable->lea scan), tools/species_table.py,
capstone disassembly (tools/disas_*.py), E8/E9 xref scans.

## The generator function (RTTI-confirmed signature)

`.?AV<lambda_N>@?0??generator@creaturegen@plasma@@YA?AV?$function@$$A6AXAEAVsprite@plasma@@@Z@std@@AEBUparameters@23@@Z@`
=> `std::function<void(plasma::sprite&)> creaturegen::plasma::generator(const parameters&)`

- CORE: **FUN_18013A5A0(record*, paint_out*)** @ 0x18013A5A0 (~55 KB region 0x13A5A0..0x144D93,
  not fully covered by .pdata; 146 lambdas embedded)
- WRAPPER: **FUN_18013A580(record*)** @ 0x18013A580 — normalize variant: builds a 252-byte
  paint record on its own stack, calls core, DISCARDS the paint record — the caller only wants
  the core's in-place mutations of the record (fills computed fields).
- The record (0x718 bytes, "parameters"):
  - +0x04 species id, valid 4..200 (197 species): `mov r10d,[rcx+4]; add r10d,-4; cmp r10d,0xC4; ja default`
  - +0x10 seed (PRNG source for every painter)
  - +0x60/+0x68 body scale / height (per-species, written by the core)
  - species dispatch: 197-entry signed-rel32 jump table @ rva 0x4ECB14 (137 unique param cases — species share presets)
  - sub-type variant byte dispatch inside cases: 10-entry table @ 0x4ED138 (5 unique targets) etc.
- Paint pipeline: species case fills a paint-params record (colors @+0x34..+0xD4 in 32-B slots,
  weights @+0xC0..+0xF4, defaults -6.0f @+0) → variant dispatch constructs the painter functor
  (lea rcx,[vftable]; mov [rax],rcx; captures 16 B params + seed; self-ref @+0x38) → later invoked
  with a plasma::sprite& to paint.

## The painters (33+ part rasterizers)

Each lambda calls exactly ONE dedicated painter: FUN_18044ab80 (base body voxel rasterizer:
w=hash%3+11 ∈[11,13], h=hash%5+13 ∈[13,17], 3-byte voxel colors, 16KB coverage bitmap at
sprite+0x18004, ~250-line), FUN_180443f90 (complex body, 2588-line), and 33 more in
0x180416850..0x18044CCA0 (FUN_1803b2860, FUN_18043bb30, FUN_1803c41c0, FUN_1803d6360,
FUN_1803ea5b0, FUN_1803b7e60, FUN_1803f6560, FUN_18040aa20, FUN_18042ac30, FUN_1804309d0,
FUN_1804327f0, FUN_180421c20, FUN_180439ef0, FUN_18043ad80, FUN_180416850, FUN_180422b70,
FUN_180429e80, FUN_180422ab0, FUN_18044a230, FUN_18044b4f0, FUN_18044cca0, FUN_18044b760,
FUN_18043dfe0, FUN_18043f4a0, FUN_18043de10, FUN_180440600, FUN_18043c7c0, ...).
Painter signature: painter(sprite*, part_id, float colors*, float params*). All randomness is the
hash `((x^0x3d)*9; >>4^; *0x27d4eb2d; >>0xf^; %N)` of (seed + per-part salt).

## The callers — where spawning/visuals hook in

- **FUN_180147080 (28 KB)** — player-record INIT: seeds from doubles @ game+0x100272b0/0x100272b8
  (×2^32, stored @+0x443ad8/+0x443ae0), gear/aura packs at game+0x4441ec..0x444278
  ({id,count} pairs 0x2100000008/0x5300000009/0xc0000000a/0xea0000000b), then
  `FUN_18013A580(game+0x443AB8)` — normalizes the PLAYER creature record — then checks the
  33-slot render table (game+0x10088308..0x10088318, 32-B stride, count < 0x21).
- **FUN_18019AAD0 (33 KB, decompile FAILED — capstone'd)** — character-state APPLY path:
  lock action-mutex (game+0x10088248), set dirty +0x101CB228, `FUN_18013A580(game+0x443AB8)`,
  set changed flags +0x443A98 + +0x4555C8 (render reload), mark caller ctx @+0x48.
  Same mutex family as action_use_item. Two call sites: 0x18019E1FF, 0x18019FE1E.
- **FUN_1802C3C30 (2692 B)** — creature-state init: category dispatch (jumptable @ DAT_180504e18,
  5 cases; flags +0x78, +0x9c8 (0x7d/0x8a), +0x9d0 (0x32), +0x9d4 (0x14), +0xa75/+0xa70),
  then generate + FUN_1801394d0(rec+0x818, rec, rec+0x9a0, ...).
- **FUN_18047F340 (3882 B)** — per-entity visual updater (THE regenerate trigger):
  memcpy 0x718 record from list entry (puVar25+0xe); compares identity
  (entity+0x3748 vs rec[2]; +0x3738 vs rec[6]; +0x373c vs rec[7]; +0x3740 vs rec[8] (u16);
  +0x3742 vs rec@+0x22 (u16); +0x376d vs rec[0xc]; +0x3750 vs rec[4]; +0x3758 vs rec[10];
  +0x71c/+0x724/+0x728/+0x72c vs paint fields) — ANY change =>
  `FUN_18013A5a0(&record, entity+0x3560)`; species 0x33 special-case FUN_1800df6c0.
  => Entity paint cache at entity+0x3560; identity keys at entity+0x3738..0x3774.

## Clientside spawn recipe (from the above)

1. Build the 0x718 record: species @+4 (4..200), seed @+0x10 (+ optional identity/gear fields)
2. Call FUN_18013A580(record) to normalize (fills +0x60/+0x68 scale/height + species params)
3. Attach to entity: write identity keys (entity+0x3738/3c/40/42/48/50/58/6d), the updater
   FUN_18047F340 detects the change and regenerates the paint cache at entity+0x3560
4. The 33-slot render table (game+0x10088308, 32-B stride) carries it to the render thread

## Bonus: game::action_use_item (the item-use action, decoded same session)

**FUN_180292B60 (620 B)** `action_use_item(game*, uint slot, bool)`:
- 200 slots (slot<=0xC7); hotbar table select: FUN_180146fb0(g) ? g+0x101D51C8 : g+0x10023EC8;
  item stride 24 B.
- placeable kinds -> **action_place_item FUN_180188E40 (1116 B)** (also called via 48-B thunk
  FUN_1801AA9B0); consume path FUN_18021C5C0; equip paths via FUN_1800DFD90(item)=1/2/3,
  pet items type 0x57/0x58, (type&~1)==0x5E; deferred-use lambda vftable @0x180501788 via
  FUN_180151720; fail sound 0x41 via FUN_180150E40(g, 0x41, ...)
- action POST (client request queue): game+0x101CB658=1, +0x101CB65C=slot, +0x101CB660=flag,
  ++game+0x101CB710 (sequence) under mutex game+0x10088248 — SAME mutex as the creature-record
  dirty flag +0x101CB228 (the "pending changes" hub).
- No direct E8 callers — dispatched via 2 tail-jump binders FUN_18028DB70 (534 B) /
  FUN_1802A4C30 (234 B), called from inventory/hotbar widget handlers (FUN_18028D330,
  FUN_18028DE00, FUN_1802F7320, FUN_1802ADA00, FUN_1802ADE70).

## Interaction button (UI consumer, 100 ms pump) — FUN_180307CF0

Two interaction sources on the widget: primary (query @+0x70, mutex @+0x640d8, value @+0x640a0,
snapshot @+0xc81f0, dirty @+8) and secondary (query @+0x64130, mutex @+0xc8198, value @+0xc8160,
snapshot @+0xc8218, dirty @+9). Availability query = FUN_1803908D0 (9 KB — reads the LIVE
interaction state; NEXT TARGET for the pickup executor). Button apply = FUN_180307810 (960 B).

Artifacts: re/cur/creaturegen-lambdas.c (40 lambdas + 2 painters decompiled),
re/cur/creaturegen-callers.c (67 funcs incl. FUN_180147080 full 4430-line decompile),
re/cur/collect-decomp-diagnostics.c (the clog thread-proc tree), re/cur/ctor-disas.txt.
