# Gallery v4 — REAL SPAWNS (v24.38, build E94D4FA2) — 2026-10-25

User request (verbatim): *"rework the 'gallery' map generator / map. currently its super broken. create an example map (generator) instead that gives us a map with ACTIVELY PLACED structure spawners at plots. check how the real game ACTUALLY decides where to spawn structures and do it the same way."*

**Status: implemented, built clean (gcc -shared -O2 -Wall, zero warnings, 528969 bytes), DLL E94D4FA2 hash-verified to all 7 tracked copies. User test pending.**

## 1. THE RE ANCHOR CORRECTION (the biggest discovery of this cycle)

All earlier "RVA mismatch" confusion came from disassembling the WRONG FILE:
- `run-blazor\releases\6b72ef65...\cubeworld-avx2.dll` = **0.1.11** (sha256 03CBFC0C...) — NOT live.
- `game-lib\releases\854fba2e...\cubeworld-avx2.dll` = **0.1.12** (sha256 8DB2477B...) — THE live module (game-version.txt says 0.1.12; plus.log pid 11020 loads from this path).

Against 0.1.12 every historical claim verifies byte-exact: `cmp sil,5` @ 0x47BC65 (bytes `40 80 FE 05 75 7E`), structq2 call 0x47BC8B (`E8 B0 88 C9 FF`, ra 0x47BC90), re-query 0x47C056 (ra 0x47C05B), dice `test cl,7` @ 0x47BCE0, patches 0x47BA83/0x47D5EE/0x487C76, and ALL 10 hook families at expected E8-site counts (surface 7, structq 16, structq2 43, writer 28, featq 3, featq2 5, inner 30, stage 2, featp 2+2). The old "mod-16 {5,6,7} candidate" theory is DEAD — 0.1.11-only fiction.

Full 0.1.12 .text disassembly: `C:\Users\User\AppData\Local\Temp\opencode\text12.asm` (126.2 MB). Sections: .text RVA 0x1000 file 0x400 size 0x492456; .rdata VMA 0x180494000 = file 0x492a00; .pdata file 0x52cc00 size 0xdcb0.

## 2. HOW THE GAME ACTUALLY SPAWNS STRUCTURES (0.1.12, decoded)

The resolver is the megafunction **0x475090..0x47D77A** (thunk `jmp` at 0x2e0fd3), scanning **every column** of every 32×32 chunk:

1. Height-table start: `[map+0xe0]`, stride `[map+0xe8]`, index `x%(W<<5)` (plus.c's watcher flattens this table to ztop).
2. Sampler 0x1800de400 (voxel out `[rbp+0x1730]`, mat at +3); scan-1 walks UP through transparent (mask r14d=0x100401 = mats {0,10,20}), scan-2 walks DOWN through transparent to the ground; **sil = the ground mat**.
3. structq presence (call 0x180114930, o[1] at [rbp+0x1734]): `vucomiss xmm9,xmm11; jbe 0x47bc65` @ 0x47bb2f/34 → **o[1] ≤ 0.5 = the GRASS path** (stock structq o[1]=0 ✓); >0.5 = the water family.
4. **Grass gate `cmp sil,5` @ 0x47BC65.**
5. structq2 (call 0x47BC8B, ra 0x47BC90).
6. **SUM gate**: `xmm0 = xmm15 + o[5]+o[6]+o[7]+o[8]+o[9]` (vaddss chain 0x47bc90-0x47bcb7) vs **xmm11 = 0.5f** (the .rdata const @ 0x18049B6E8, `vmovss` @ 0x18047666b), `jb 0x47bce9` skips. (xmm11 was NOT caller-supplied — it's a constant; verified by dump `18049b6e0 6f12833a da0fc940 0000003f` = 0.5f @ 0x49b6e8.)
7. 1/8 dice `test cl,7` @ 0x47BCE0 (NOPed by pm_patch_dice) → `je 0x47c036`.
8. Type dispatch 0x47C036: re-query (ra 0x47C05B), argmax over o[5..9] → esi = type 5..9 → %360 rotation hash → jump table 0x1804D0564 → branches 0x47c134/0x47c2fc/0x47c302/0x47c310/0x47c324 (**record words 0xc/0xd/0xf/0x10/0x11**, size 0.15f/0.2f/0.2f/0.2f/0.9f, variant sil=6/2) → **common push tail 0x47CB54** (cap 0x2000; six push tails total).
9. Record layout (64B): +0 WORD type, +8 QWORD x<<32|0x80000000, +0x10 y<<32|0x80000000, +0x18 z<<32, +0x20 FLOAT size, +0x24 FLOAT rotation, +0x28 four 1.0f ([0x18049B290]), +0x38 BYTE variant. Consumed by 11 materializer readers (0xf0346, 0xf155b, 0xf73d2, 0xf75c6, 0xf8113, 0xfa157, 0xfb879, 0xfdaa5, 0xfe397, 0x105eb7, 0x15a249 in 8 functions 0xEEA30..0x15AC97).
10. Stock build-end pending check (0x47d5ec: `test al,al; jz +0x42`, else 3 queue checks incl. [chunkctx+0x80048]) bumps [map+0x1e8] and re-queues; the NEXT build claims the queue (0x474d00 swap) and the materializers stamp.

Materializer stamp sites (all already in plus.c's v24.22 sets — identical in 0.1.12): writer RAs 0xF87E7/0xF886F/0xF8903/0xFBEAA/0x10D25E/0x156E0D; inner RAs 0xF23E5/0xF4061/0xF4321/0xF4B0B/0xF4C9C/0xF506A/0xFB614/0xFBBEF/0xFFD84 (+0x10A891/0x10AD15/0x10C1D6/0x10E0E2/0x10E953/0x1568E7) + the resolver's 0x47ED4B. Terrain writer stamps 0x4776EF..0x47E718 identical.

## 3. ROOT CAUSE OF "SUPER BROKEN"

The v24.26 replay exhibits sat ON the plot centers: scan-2 landed on the exhibit's WOOD roof → sil ≠ 5 → the grass gate failed at the EXACT centers → the game's spawner never engaged (pid 11020: structq ANCHOR lines but ZERO "gal: CENTER structq2"). Compounded by: the cold serve (SUM=0) and the v24.28 pending-check patch (records queue but never get consumed — "galreg=5, zero rtype stamps").

## 4. THE v24.38 FIX (plus.c, 15 edits — all verified in-source)

1. **Replay stood down** — `CWO\tools\plus.c:3651`: `(g_pm_replay || g_pminj) && z == g_pm_ztop - 1)` gates the pm_exhibit_column call; new one-shot arm file pm-replay.txt re-arms the old behavior (`plus.c:5284-5296`; path setup `plus.c:6627`; declare `plus.c:2030`).
2. **Serve hot always** — `plus.c:3072`: `if (g_pm_replay && g_pm_nshapes > 0) {` (was `!g_pm_capnow && ...`) — the cold branch is replay-armed-only; the default falls through to o[1]=1.0, o[5+ty]=3.0, others 1.0 (SUM=7.0 ≥ 0.5, 14× margin).
3. **Pending-check patch replay-arm-only** — `plus.c:5349`: `if (g_pm_mode == 4 || g_pm_replay)` (was `if (!g_pm_capnow)`); mode 4 (matdebug) keeps the patch, normal mode-3 keeps the gate STOCK so the game's own consumption loop runs (capture-proven).
4. **Pads on all 40 plots** — `plus.c:3630`: `pidx >= 0 &&` (dropped `pidx < g_pm_nshapes`); PM_PAD_R 12→20 (`plus.c:2008`, 41×41 lawns, fits the 96-block interior).
5. **Museum wave** — pm_gal_type: `return ((ux / PM_GAL_CELL) + (uy / PM_GAL_CELL) * 8u) % 5u;` — plot (i,j) owns type (i+j*8)%5: all 5 types evenly, consecutive plots differ, stable per plot.
6. Armed line "plotme armed v24.38" (`plus.c:4844`) + gallery-v4 description (`plus.c:4859`) + "gal: REAL SPAWNS v24.38" arm log (`plus.c:5331`) + the corrected 0.1.12 decode comments (structq2 serve comment ~3095-3107, the v24.26 block addendum ~1985-1991).

Unchanged (capture-proven): featq 0.0, producer-dice patch, anchor zeroing, dice NOP, scanlimit 255, water kills, z-ceilings (PM_CAP_ZMAX 128), all stamp sets.

## 5. TEST + DEFERRED

- USER TEST: panel Play, world type gallery → real structures on the 40 pads (5 types, museum wave). Log proofs: "gal: REAL SPAWNS v24.38", "gal: CENTER structq2 #n ... ra=47BC90", "gal: RESQ #n ... ra=47C05B", "gal struct write #n ... ra=F87E7/..." — watch canc= (re-queues by design; permanent 1/sec climb = report).
- Type 9 (word 0x11) has its own validator + 1/5 dice — a bare pad = that dice failed (deterministic).
- DEFERRED: REAL-mode re-arm (gated on the v24.37 matdebug retest), cwoe.exe republish (embedded payload still v24.36), the stale bin\Release DLL copies (untracked).
