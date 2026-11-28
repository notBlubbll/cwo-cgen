# Client mob AI — full architecture decoded (2026-10-25)

**THE ASK**: how much client-side logic does the client have for SPAWNED mobs? (user playtest:
"sheep wander client-side; aggro mobs follow a player forever once attacked — all clientside")
→ determines how little the emu server must simulate.

**ANSWER: the client runs the COMPLETE world/creature sim locally. The wire is a merge channel,
not a simulation feed. EMU Phase 1 = spawn intros (+ optional relay for hosted legs) and nothing
else. This is now proven structurally, not just behaviorally.**

Build analyzed: cubeworld-avx2.dll 854fba2e (ImageBase 0x180000000). All RE via
cubeworld-full-disasm.txt (UTF-16LE, Intel syntax) + strings_rva/str_at/disasm_extract tools.

## 1. The main world frame tick (THE pipeline)

Function spans ~0x18015b1e2..0x18015cbxx. Per frame, in order:

1. **dt**: QPC (`0x180492de0`/`0x180492dd0`), frequency sanity `cmp rbx,0x989680` (10 MHz),
   dt in µs (`imul rax,0x64`) accumulated at world+0xff97930; frame counter world+0xff97908++.
   Verbatim: `18015b276: cmp rbx,0x989680` / `18015b287: mov QWORD PTR [rbp+0x968],rdx`
   (after `imul rdx,rax,0x64`).
2. **33-creature local sim loop** (r12d 0..0x20): see §2.
3. **Network ingest**: `call 0x180434c50` (replicated-values store) then
   `call 0x1804391b0` (entity spawn/update applier), both with rdx = frame object
   world+0xfe96250. Verbatim: `18015c82c: lea rcx,[rsi+0xff271a0]` /
   `18015c836: call 0x180434c50` / `18015c841: call 0x1804391b0`
   (rdi = entity array world+0xfeb4908).
4. **Reconcile**: zip-walk 33 pairs (0x278-state × 0x3788-entity) matching
   identity+name+custom-name (string eq fn 0x1801331d0).
   Verbatim: `18015c8d0: add r13,0x3788` / `18015c8d7: add r12,0x278`
   / `18015c8de: cmp r13,0x72888` (33×0x3788 loop bound).
5. **Local-player apply**: first actor entry with [entry+0]==0 in the standing actor vector
   world+0xfe6a990..0xfe6a998 (0x9a0 stride); 32-byte change-detect vs shadow buffer;
   applies pos/time into player block world+0xfe098c8/+0xfe098d8/+0xfe09978.
   Verbatim: `18015c403: mov rcx,QWORD PTR [rsi+0xfe6a998]` /
   `18015c425: add rax,0x9a0`.

## 2. THE LOCAL CREATURE SIM (the "all clientside" proof)

**Creature sim array = world+0x443a00, 33 slots × stride 0x121d8** (74,200 B/creature!), active
byte at creature+0. Three parallel 33-qword pointer arrays follow at world+0x6996d8,
+0x6997e0, +0x6998e8 (array end = 0x443a00+33×0x121d8 = 0x6996d8 — the pointer arrays start
exactly at the end).

Per-creature per frame, the tick BUILDS an **actor record (0x9a0 B)** on the stack
(rbp-0x38) and push_backs it into a vector (rbp+0x990 begin/end/cap):

```
18015b351:  imul r13,rax,0x121d8          ; creature slot
18015b358:  cmp BYTE PTR [rbx+r13*1],0x1  ; active gate
18015b362:  mov rcx,QWORD PTR [rdi+rax*8+0x6996d8]  ; per-creature pointer
18015b705:  mov r8d,0x9a0                ; memcpy actor into vector
18015b717:  add r13,0x9a0
```

Actor fields built from creature fields:
- creature+0x20..0x738 (0x718 B) → actor+0x38 (the "entity body prefix")
- creature+0x21 = **CLASS byte 1..4** → nibble table `movabs rdx,0x15007300500037; shr rdx,(class-1)*4`
  → {class1:0x37, class2:0x50, class3:0x73, class4:0x15}; second table 0x3400330032005f →
  {0x5f,0x32,0x33,0x34}; special `[r13+0x24]==0xb8` → 0xb4.
- creature+0x22 = **VARIANT byte**, dispatched through jumptables at 0x1804ab804 and
  0x1804ab814 (4 cases) → ids {0x71,0x86,0xaf,0x70,0x6c,0x61} and {0x95,0xb1,0xae,0x2f,0xb0,
  0x8e,0xa0,0x8d} (sound/anim families).
- stat getters: 0x180135a10 (×3, f32 → actor+0x948..0x954), 0x1801e0490 (class/type/dword in →
  f32 → actor+0x958), 0x180133db0 / 0x180134b40 (u16 → +0x95c/+0x95e),
  0x1801b4b30 (byte → +0x960).
- float blocks copied: creature+0x740..0x878 → actor+0x738..0x870; +0x11a40..0x11a80 →
  actor+0x840..0x8c0; +0x119c0.. → actor+0x800..; xmm at creature+0x121c4 → actor+0x958 region.

**This 0x9a0 actor record is THE universal actor format**: the local sim emits it per creature
per frame; the wire decoder emits it per incoming remote actor; the entity applier consumes it.

## 3. Entity spawn/update applier (0x1804391b0, frame = arg rdx)

Walks incoming actor queue [frame+0x20]..[frame+0x28] (0x9a0 stride):

```
1804392f9:  mov eax,DWORD PTR [r12]      ; entry's target entity index
1804392fd:  cmp rax,0x20                 ; instance id bound (33 slots)
180439306:  imul r14,rax,0x3788          ; entity slot
180439324:  call 0x1804932a0             ; memcpy 0x718 from entry+0x38
```

**Entity identity = 16+ bytes at entity+0x3738..0x3750** {u32,u32,u16,u16,byte(+0x376d),
…,u64(+0x3750)}, identity qword at +0x3748; matched against entry+0x8..0x30:

```
180439338:  mov rax,QWORD PTR [r15+0x3748]
18043933f:  cmp rax,QWORD PTR [r12+0x8]
```

- Match (present + identity) → UPDATE path (0x180439a00 → the +0xe50/+0xe58/+0xe60 int-pos,
  +0xe90/+0xe98 float-pos, +0xec4 velocity writes at 0x18043a42d..0x18043b7aa, delta-derived).
- No match → **SPAWN path** 0x1804393c0: init sub-objects entity+0x3560 (fn 0x1801373d0),
  +0x17f8 (fn 0x1800ad450), +0x33d8 (fn 0x180141ce0/0x180141e10), zero the -1/-1 lookup tables,
  `mov DWORD PTR [r15+0x365c],0x2` (state=2), +0x3674=1, +0x3688=1, +0x369c=1 …
  This is where wire intros materialize entities — **the spawn channel is this applier**.
- Name = std::string at entity+0x718 (size/SSO machinery at +0x71c.., heap at +0x82c/0x834),
  custom-name at +0x365c region (state dword 2 = spawned-fresh).

## 4. Replicated-values store (0x180434c50)

Object at world+0xff271a0: **1024 slots × 0x1a0** (end sentinel +0x68000), double-buffered
(slot+0x00..0x78 vs +0x80..0xf8), present byte +0x194, timestamps +0x180/+0x188.
Fed by a 0x90-stride queue [frame+0x38]..[frame+0x40]; index bound `cmp rax,0x3ff`
(= the earlier mystery "0x3ff sites"), tick-freshness threshold f64 0.01 s
(`vucomisd xmm0,[0x18049efb0]`). A 0x340-stride second table (512 pairs) gets flag-cleared
afterwards. Error string: 'instance ID OUT OF RANGE!!!!!' (0x1804e4e67).

This is the 0x0024-style **world-value replication** (world ticks/parameters), separate from
actors.

## 5. Where the 0x3788 entity position comes from (settled)

ALL writers of entity int pos (+0xe50/+0xe58/+0xe60) and float pos (+0xe90/+0xe94/+0xe98):
- spawn/init 0x1801dda1f/0x1801dda3d (+z const 2.16f) — inside the applier pipeline;
- wire-apply 0x18043a42d/0x18043a615/0x18043b628/0x18043b7a2 (delta math);
- constructors/zero sweeps only (0x1801b5xxx, 0x1801db3b7).
No per-frame local writer → **the 0x3788 array is the network merge view**, and
0x180131xxx (reads +0xe50/+0xe90, writes a stack packet buffer) is the **C→S publish
serializer** — the client is architected to STREAM its local sim up to the server/host
(host-authoritative co-op model). The renderer path is local sim → actor → 0x980 replica
(received/simulation/target/interpolated states, publish loop 0x18016a0a7/0x180131c01).

## 6. Interaction/aggro machinery (what the client has locally)

- Player target index world+0xfe0a250/0xfe0a254 (0xff=none, ≤0x1f), gate byte at +0xfe0a1ec,
  list index +0xfe0a1f0 (bitmask 0x1fdf selects valid entries), state byte +0xfe0a26c is a
  **UI panel state machine** (0x1801723a0: 11-case jumptable at 0x1804abfb8 dispatching
  widget-draw fns, optional sound 0x180253b00) — NOT mob AI.
- Target-selection loop 0x18016db00: over 32 entities, class byte entity+0xe30 bitmask
  {1,2,5,7} gates attackability, highest life wins — player-side target logic.
- The 0x459E cnt15 wire family ([cellX,cellY,instID,-1,-1,playerId,…]) = creature↔player
  interaction records (tape: 58 tags 0x459E..0x48B9, 3-4 pkts each, first at tick 3296+).
  **Handler not yet located** — see §8.

## 7. Constants decoded (AI/apply contexts)

0.01 s (frame freshness), 33.333 (1/0.03s = 30 fps), 0.5, 100.0, 0.025, 1.2, 1e-4,
2.3283064e-10 (= 2^-32, int→float fixed-point scale), 0.001, 255.0 (sprite alpha),
32.0, 0.6, 1024.0, 0.000878906457182893 & 0.007812501830630935 (coordinate scale converters).

## 8. Still open (ranked by EMU value)

1. **03-record → frame decoder (tag dispatch)**: the frame object (world+0xfe96250,
   embedded vectors +0x20 actor queue, +0x38 value queue) is referenced by the tick only;
   the network thread fills it through another root we haven't found. No tag immediates
   exist anywhere (no `cmp ?,0x459e/0x7fa/…`) → dispatch is table/data-driven upstream.
   The walker clusters at 0x1800a9e00-0x1800ad000 turned out to be the WORLD-CELL STREAMER
   (0x640b8 cells, PRNG `imul 0x27d4eb2f` seeded by cell coords, chunk dirty-bit system
   globals 0x1806c6578/0x1806c6218/0x1806c2b70) — not the record walker.
2. **0x459E handler semantics** (aggro/damage channel into the sim).
3. **Life/damage channel** — unchanged: needs a real-leg combat capture (CAPTURE-ALL while
   fighting/killing a monster); s2 capture re-check: exactly 1 creature-family packet
   (fa070300), 0 interaction (9e450f00) → old 36.9GB capture stays ground truth.

## 9. EMU implications (final)

- **Phase 1 confirmed minimal**: send spawn intros (7-block families, identity-by-cell,
  type/model cnt2, seeds cnt4) at world entry; the client simulates EVERYTHING after that
  (wander, aggro, chase — matches playtest: mobs wander/aggro on emu legs with no server sim).
- The client will PUBLISH actor state C→S (0x180131xxx serializer) — the emu should ACCEPT and
  (for emuHosted with multiple players) RELAY those; that is the intended co-op data path.
- Sparse updates (real capture: 213-217 packets/zone/session ≈ 1 per 21 ticks) are
  corrections, not simulation. Replaying tape updates is valid but optional.
- No periodic keep-alive needed for creature persistence (creatures persist whole session
  once spawned, both in captures and on emu legs).
- For killable mobs: still blocked on the damage channel (§8.3) — spawn-only gives
  unkillable-but-live mobs, exactly what playtest shows.
