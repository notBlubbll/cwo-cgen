# Monster spawn mechanism & determinism (CWO wire + client-dump analysis, 2026-10-22)

Question: *"check if monster spawns are deterministic from the server or how the real server spawns them."*
Method: correlate the client's own creature diagnostics
(`%LOCALAPPDATA%\WOLLAY\CUBEWORLDOMEGA\DIAGNOSTICS\creatures-*.txt`, 23 dumps, 10-12 → 10-21)
with wire bytes — the Oct-14 production tape (`run-emu\tape.hex`, ticks 1..8074) and the
Oct-21 captures (`run-mitm\cap-join-1235.jsonl`, `cap-1235.jsonl`).
Tools built this session: `creature_census.py`, `spawn_wire_scan.py`, `spawn_zone_extract.py`,
`spawn_determinism.py`, `spawn_timeline.py`, `spawn_cap_census.py`.

## Verdict (one paragraph)

Spawns are **server-authoritative and pushed** — every creature's identity, type, model and
appearance seeds ride s2c record streams; the client never sends spawn data. The **cell grid
is world-fixed**: the same cells get creatures in every session (days apart). But the
**per-creature content is NOT deterministic** — each session the server re-rolls the instance
set, the seeds (and with them the visual variants), models, counts, and the X field per cell.
Within one session the set is stable (creatures persist with identical seeds for the whole
session). So: *layout deterministic, individuals per-session random*.

## 1. The identity tuple is a world cell, not an entity id

The client's `id= A B C D` line is `(cellX, cellY, X, instance)` where **cell = position >> 10**
(1024-unit world cells):

- cap-join s2c player position record `0x5C37 cnt=2 [2118149592, 2316435336]`;
  `2118149592 >> 10 = 2068505` — the same "worldId" the client reports for creatures of that area.
- Oct-14 creatures at X≈2118150136 (client pos `2118150138.74 2316433072.47 635.81`) carry
  identity `(2068505, 2262141)` — i.e. (X>>10, Y>>10) of their position.
- Neighboring ids are consecutive: 2068504/2068505/2068506 × 2262139..2262147;
  3061772..3061777 × 2453693..2453697. A grid, not hashes.

The "instance" (4th field) does **not** appear in any intro or update record examined
(see §3) — likely client-local bookkeeping. All semantically meaningful fields are on the wire.

## 2. Wire↔client 1:1 proof (Oct-14 tape session = dump `creatures-1791984663808`)

The tape's seed record values appear verbatim in the same-session client dump — this pins the
session and validates every field mapping:

| wire (tape tick 102, 1200B world snapshot, rec#45) | client dump |
|---|---|
| `0x07FA cnt=3 [2068505, 2262141, 13107200]` | `id=(2068505 2262141 0 200)` |
| `0x0806 cnt=2 [1, 194]` | `model=194 type=1` |
| `0x0809 cnt=4 [3095649302, 1376177266, 3283402710, 13]` | `seeds= 3095649302 1376177266 3283402710` |

Same for the other tape creatures: inst 22 → `0x09BA [257, 32, 7, 29]` + `0x09BF` seeds
`(3497439384, 253655010, 929088821, 5)`; inst 47 → `0x0D28 [1, 105]` + `0x0D2B`
`(4139692949, 227661317, 32631159, 7)`; inst 48 → `0x0B72 [1, 105]` + `0x0B75`
`(2232544439, 1383490116, 3959117281, 7)` — all match the dump's `seeds=` lines exactly.

**Conclusions**: type+model and the three appearance seeds are SERVER-assigned (they cross the
wire s2c; the client just renders). The trailing small value (13/5/7/7) and the extra
single-seed record (`0x080E/0x09C4/0x0B7A/0x0D30`) are further per-creature seed/counter data.

## 3. Per-creature wire layout (block addressing)

Each creature = its own record-block family, tagged `tag = (block << 6) | var` with a
**constant 7-block stride** between creatures (blk31 → 38 → 45 → 52 for inst 200/22/48/47):

```
[blkN  ] identity      cnt3 [cellX, cellY, packed(0xC80000-style)]
[blkN+1] flags          [257]                    (type-7s inline: [257, 32, type, model])
[blkN+1] type/model     cnt2 [type, model]        (type 1 = passive critter, 7 = monster)
[blkN+1] seeds          cnt4 [seed1, seed2, seed3, small]
[blkN+1] extra seed     cnt1 [seed4]
[blkN+1] position       cnt3 [X, encoded-Y, 35345]   (X plain integer; 35345 = cellY >> 6,
                                                      2262141 >> 6 = 35345; Y encoding unresolved)
```

After the intro, per-creature updates stream as small packets (52-120B) with the identity in
the lead record: tick 3274 `0x0024 cnt3 [2068506, 2262141, 2949120]` + movement deltas
(`0x0018/0x0355/0x0459`), and a rich state family `0x459E..0x48B9` (58 tags, 3-4 pkts each)
at ticks 3296+: `0x459E cnt15 [2068506, 2262141, 2949120, -1, -1, 598, ...]` — creature
identity + the PLAYER tuple (-1,-1,598) = the creature↔player interaction family.
Zone (2068506, 2262141) got **217 packets, ticks 102→4659** — creatures persist the whole
session once spawned.

**All creatures first appear at tick 102 inside the 1200B world-entry snapshot** (the same
packet that carries the account roster 0x4c22 family) — no dedicated one-shot spawn packet
exists; the periodic 03-record snapshots ARE the spawn channel. The short tape session
(8074 ticks ≈ 4.5 min) shows no mid-session new-cell introductions (player didn't travel).

## 4. Determinism census across sessions (client dumps)

Zone (2068505, 2262141) — populated in 10-12 ×4 sessions, 10-14, 10-15 ×2:

| session | instances | X | seeds |
|---|---|---|---|
| 10-12 12:14 | 147, 149, 168, 170-174, 201 | 1 | e.g. (4088435254, 4081449187, 4276485429) |
| 10-12 12:22 | 10, 12, 146, 170, 171, 194, 199, 200 | 1 | same as 12:14 for inst 170/171 (8 min apart, identical seeds) |
| 10-12 12:49 | 13, 169, 190-196, 198 | 1 | new set |
| 10-12 22:24 | 26-31, 46-48 | 2 | new set |
| 10-14 (tape) | 19, 21, 22, 200 | 0 | new set (models 29/194) |
| 10-15 | 170, 171 + new | 1 | new set |

- **Same cells every session** → the spawn grid is a fixed world property.
- **Different instances/seeds/models/counts/X every session** → per-session (re)roll.
- **Within a session stable**: inst 170/171 identical seeds in dumps 8 min apart; inst 24
  identical 1 min apart; the tape's creature B streamed 217 update packets over 4500 ticks.
- Also fixed across sessions: which cells are EMPTY (the cap-join join window at cell
  (2068505, 2262143) had zero creature intros in 2510 s2c rows — cells differ in spawn role).

The player itself: id (-1, -1, X, 0), X per-session (598 in the tape session, 75/111 on
10-21 evening); the player's **seed1 equals the ORIGIN card value** (286331161 = 0x11111111
after ORIGIN `11111111`; 810/81 after the 10-21 creation) — ORIGIN is client-side for the
PLAYER only and never applies to monsters.

## 5. cap-join `0x588C` family — NOT creature intros

The 30 transient zone-like pairs in cap-join s2c are a different subsystem:

- All s2c, tiny packets (72-156B), block-353/354 var updates with flag-like values
  (28, 56, 0x1C00000, 0xC0000000) + ONE id pair per packet (`0x588C cnt2 [6736708, 4974933]`).
- No `[type, model]`, no seeds, no names, no life — fails every creature signature.
- Pairs arrive progressively as the player moves (~1 per 0.5-0.7s); ids are grid-adjacent
  (7734921 next to 7734922, same 10242321); one pair `(7734922, 10242321)` persists across
  the session boundary 16:10 → 16:29 (33 records in cap-1235, the whole creation session).
- Zero hits for real creature cells anywhere in either capture (captures end 16:29 UTC;
  the evening dumps are 17:12+ — different window).

Classification: **region/landmark streaming family** (blocks 353/354; exact semantics open —
candidate: region-grid announcements near the player). The tape's analog `0x562C
(8388574, 8388573)` = (0x7FFFFE, 0x7FFFFD) — a degenerate/empty pair there.

## 6. Emulator implications

- **REPLAY leg**: replaying the tape reproduces the Oct-14 session's creatures verbatim —
  their full intro families (ticks 102-105) and 4500 ticks of updates are in the tape.
- **CUSTOM leg** (to have mobs): synthesize per-creature 7-block families inside the world
  pusher snapshots: `[cellX, cellY, packed]` identity + `[type, model]` + `[3 seeds + small]`
  + `[extra seed]` + `[position]`, then stream `0x0024`-lead update packets + the
  `0x459E` interaction family. To mimic the real server: **fixed cell grid, per-session
  re-rolled seeds/instances/models/counts**. No c2s handshake is needed for spawning — it is
  pure push.

## 7. Open details

- Wire Y encoding inside the position triple (`[X, 4.13e9, 35345]` vs client Y 2.31e9) —
  X is plain, Y is transformed somehow; 35345 = cellY >> 6 exactly.
- The `instance` field's wire location (probably client-local; not in intro or update records).
- `X` field (0/1/2/3 per creature) semantics — per-session value, wire location unfound.
- `0x588C` region pair semantics (map/landmark layer?).

## Snippet proof (grep-able)

- tape tick 102: `fa070300 19901f00 7d842200 0000c800` → `0x07FA cnt3 [2068505, 2262141, 13107200]`
- tape tick 102: `09080400 f2683eb8 3491a286 7aeb3700` → `0x0809 cnt4 [3095649302, 1376177266, 3283402710, 13]`
- dump: `simulation present=1 ... id= 2068505 2262141 0 200 model=194 type=1 ... seeds= 3095649302 1376177266 3283402710`
- cap-join tick 12: `8c580200` + `[6736708, 4974933]` → the 0x588C region family.
- cap-join player pos: `375c0200 2118149592 2316435336`-style record → cell = 2068505.
