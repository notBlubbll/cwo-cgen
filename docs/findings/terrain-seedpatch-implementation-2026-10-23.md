# Terrain seed patch — implementation (2026-10-23, part 3)

## What was built

**Per-server world reseed via in-memory runtime patch**, delivered through the
existing injected `speedhack-x64.dll` (same machinery as the desync-kick
guard). Nothing on disk changes — cwo+ untouched, auto-updater never sees it.

## Design

- `seedpatch.txt` next to the DLL carries **one master seed** (hex u32; empty/unparsable = 0).
- The DLL derives the **12 landscape constants** from the master with the
  engine's own avalanche (`(h^h>>13)*0x4bf19f61, ^h>>16`, per-slot salt
  `(k+1)*0x9e3779b9`) — every field stays statistically independent.
  A literal all-zero of the 12 constants would collapse the 6 climate fields
  and 4 row salts into identical functions (repetitive map); master 0 derives
  a fully varied world, so "seed 0" is both the demo default AND a good map.
- **17 instruction sites** patched (12 constants; the 4 row salts have 5 shared
  copies in orchestrator/consumers — same derived value per slot, so they can
  never disagree). All are `add/lea imm32` — only the imm32 changes.
- Every signature verified **unique in build 55ece943 (1 hit each)**; the
  coincidental `0xfad18c3f` bytes at `0xea568/0xea58c` are `81 c6` (add r14d)
  — cannot match. On an unmatched build a missed row leaves stock in place.
- One-shot per process: master is read once at arm time; once patched the
  stock byte patterns no longer exist — mid-session edits of seedpatch.txt
  are ignored (the map is fixed at launch).

## Files changed

- `CWO\CWO\tools\speedhack.c`:
  - `guard_sig` inner arrays de-const'ed (runtime-writable `g_seedcfg` table).
  - `guard_patch_region` → `sig_patch_region(tag, tab, ntab, base, size)`;
    `guard_patch_scan` → `sig_patch_scan(tag, tab, ntab, total, counter)`
    (table-driven, shared by guard + seed tables).
  - New section: `g_seedtab[]` (17 rows: sig bytes + imm offset + slot),
    `seed_av()` (avalanche), `seed_arm()` (parse master → derive 12 → build reps),
    gates `g_spath` (`seedpatch.txt`), counters `g_shits`/`g_sarmed`.
  - Watcher: seed arm+scan every ~2s; DllMain: gate check + first scan at attach.
  - Build: `gcc -shared -O2 -Wall` — clean. New DLL SHA256
    `27D7A3ADC6C77C3799220C073B2268C9E59018A1F86D6F5697536C05EB84D661`,
    copied to `CWO\WollayClient.Blazor\speedhack-x64.dll` (embedded payload).
- `CWO\CWO\WollayClient.Blazor\Services\GameService.cs`:
  - `SeedPatchFile` property (`CwoPaths.RunMitm\seedpatch.txt`).
  - `SeedOfHost` dictionary: `["wollay.win"] = "0"` — per-hosted-server map seed.
  - Launch arm block: `emuHosted` writes the seed (logs `seedpatch: armed`);
    every other mode clears a stale gate (replay/emu/vanilla keep stock map —
    their recorded/tuned content matches stock terrain).

## Site map (sig = opcode+imm32; imm = offset; slot = derived constant)

| slot | constant(s) | sites |
|---|---|---|
| 0 primary | 96a75bf9 | 1 (`05` add eax) |
| 1..6 climate | fad18c3f f5a3187e f074a4bd eb4630fc e617bd3b e0e9497a | 6 (`8d 88` lea ecx,[rax+d]) |
| 7 region field | dbbad5b9 | 1 (`05` add eax) |
| 8 rowsalt A | 42eeca09 | 2 (`8d 88` + `8d 82` lea) |
| 9 rowsalt B | 79351b1a | 2 (`8d 88` + `44 8d 82`) |
| 10 rowsalt C | 2206e214 | 3 (`8d 88` + `44 8d 82` + `81 c2` add edx) |
| 11 rowsalt D | 3b0b357e | 2 (`05` add eax + `81 c1` add ecx) |

## Verification path (pending)

1. Local test: run the newly published exe → Play CUSTOM-HOSTED (wollay.win)
   → the map should be visibly different from stock (master 0).
   Check `%LocalAppData%\Wollay\CubeWorldOmega\diagnostics\` speedhack log:
   `seedpatch armed - master=0x00000000 primary=0x<derived>` +
   17 `seedpatch: <name> @ <addr>` lines + `hits=17`.
   clog stays clean (terrain rejection events are output-sanity only).
2. Content re-tune AFTER reseed: ladder018 fixed positions, warps.json,
   sheep placement, custom-pusher creature placement (all tuned to stock map).
3. Then: zip → box flip → stamp → changelog (docs §5 flow).

## Publishing

Recipe unchanged (docs/client-desync-guard-patching.md §5): dotnet publish
with CwoeGameLib/CwoeOverlayWwwroot/CwoeWarps → copy as cwoe.exe → zip →
Copy-Item -ToSession → flip → stamp zip LastWriteTimeUtc = build time →
update changelog in `CWO\WollayEmu\site\index.html` → upload to box `forge\site\`.
