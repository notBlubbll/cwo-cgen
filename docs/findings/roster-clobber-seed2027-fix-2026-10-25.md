# ILADRIS/CLANA roster clobber + custom seed 2027 — fixes (2026-10-25 01:40)

## 1. "Local server only has ILADRIS and CLANA" — ROOT CAUSE + FIX (deployed, live-verified)

### Root cause
The world tape's player-sync packets carry ROSTER-FAMILY slot records for the
RECORDED 0.1.8 demo players: slot 0 = ILADRIS (0x4ea4[2]{"ILADRIS"}/0x4ea8[1]{7}/
0x4eaa[1]{7}), slot 1 = CLANA (0x4eac[2]/0x4eb0[1]{5}/0x4eb2[2]{1,2}). These are
the EXACT tag family `BuildRosterBlock` synthesizes for the char roster
(4ea4+8i / 4ea8+8i / 4eaa+8i). The client's char list reads the same slot
table, so every world entry / steady cycle re-served the tape names and
clobbered the account roster (slots 0/1 overwritten; slot 2 dropped because
the tape carries only 2 slots) — the client listed "only ILADRIS and CLANA",
and the select on them packet-looped ("only clana is selectable").

Carriers (byte-scan, `A44E0200`/`AC4E0200` + ASCII lanes):
- ladder018\p0013 (1008B, plain-framed) / p0015 / p0017 (936B, seg-framed) —
  SCRIPTED world-entry packets (idx < ScriptedCount=27) → served on EVERY
  world entry + rescue re-push.
- ladder018-create\p0015/0018/0021/0024 + p3688/3691/3694/3696 (latter =
  STEADY cycle), ladder018-select\p0013/0015/0017.
- p0015's span also carries 0x4ee4[4]/0x4eef[6] records (tape-player data,
  OUTSIDE the slot family — left untouched).

### Fix (serve-time, all paths)
`Ladder018.Create01111.cs`: NEW `PatchTapeRoster(pkt)` — signature-scan for
`0x4ea4 cnt=2 + 8 ASCII lanes`, walk forward while tags stay in the slot
family, splice `BuildRosterBlock()` (the full account roster, exact roster-push
encoding) over the span; [12:14]=len-16 always, [32:34]=len-40 plain-framed
only (flags 00000100). Empty account roster → tape verbatim (legacy replay).
Called from `Restamp()` (Ladder018.cs) → covers scripted + steady + rescue on
all three sets. Published to run-emu 01:28:05 (WollayEmu.Game.dll 193,024B).

### Live verification (user session 01:33:45+, panel emu pid 21340)
- `world scripted p0013 sent (1040B)` = patched (1008B + our 3rd slot).
- Client's 576B create-family ack echoes the full slot family (a44e..ba4e).
- `SELECT char[1] 'ELARIA' (roster click, char screen - armed, staying silent)`
  → 3s → `SELECT CONFIRMED slot 1 'ELARIA' L42 -> serving world entry` →
  `entering world ... -> world steady`. NO ILADRIS/CLANA, no click loop.
- In-world cosmetic: the tape's wandering demo players now wear our roster
  names (same slot table feeds both).

## 2. "Custom seed 2027 not applied" — ROOT CAUSE + FIX (panel republish DEFERRED)

### Root cause
- Armed seed was master=0x00000bb8 (3000), NOT 2027 (0x7eb): `run-blazor\seed.txt`
  (= "3000", written 10/24 04:06 by the in-game /seed chatcmd) OVERRIDES the
  per-host map on every custom/custom-hosted launch (speedhack.log: all
  sessions since = `master=0x00000bb8`).
- Even without the override, 2027 was mapped ONLY to host wollay.win — the local
  custom leg (127.0.0.x) and the box (100.110.252.49) fell back to "0".
  The requirement's "default seedpatch seed 2027" was not implemented as a
  default at all.
- The DLL itself works fine on 0.1.12 (pid 7232, 01:33:51): guardpatch armed +
  9 sites, seedpatch armed master=0xbb8 primary=0x706f1f15 permtable=rekeyed,
  zone1b/zone2b + zone3-7 + macros + perm 32 rows × 3 copies (the .data
  0x52EE98-family), hits=604.

### Fix
- `GameService.cs`: NEW `DefaultSeedHex = "000007eb"`; both the launch arm
  block and `SeedInfo()` now use `ovr ?? SeedOfHost[host] ?? DefaultSeedHex`
  (2027 is now the true default for ANY custom/custom-hosted host).
- `run-blazor\seed.txt` set to "2027" — **effective immediately at the user's
  NEXT Play**: the RUNNING panel re-reads seed.txt per launch, so no republish
  needed for the 2027 value; the fallback code fix needs the §4b panel
  republish + restart (DEFERRED — user mid-session).
- Open RE watch item (unchanged): if the world still LOOKS stock after all 604
  hits, the next RE round targets the 0.1.12 boot-materialized .data derived
  state (d18 selectors) — findings seedpatch-guardpatch-01112 §3.

## Deploy state
- run-emu: republished 01:28:05 (roster patch; live).
- Panel code: GameService edits BUILD CLEAN; republish per cookbook §4b
  DEFERRED until user done (restart kicks their game).
- Box (custom-hosted): still needs the 0.1.12 DLL + ladder01112 templates +
  this roster patch (on user go).
