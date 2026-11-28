# v24.42 DLL — matdebug cave at the ACTUAL spawn + per-digit number colors

**Build**: `plus-x64.dll` CRC32 **B6324E93** (gcc -shared -O2, exit 0, 529,402 bytes;
armed string "plotme armed v24.42" verified in the binary). Deployed + CRC-verified
to ALL 10 copies: tools, run-mitm, WollayClient.Blazor{,panel-publish,
bin\Release\net11.0{,\win-x64,net11.0-windows\win-x64}}, panel-publish,
run-blazor{,\run-mitm}. No game process was running at deploy (only the panel) —
run-mitm was unlocked.

## The spawn ground truth (the decisive evidence)

The natural matdebug spawn is the **RECORDED world-entry anchor** (world
**-1822056340, -1205457327**), NOT the map center:

- pid 17832 (10:41 today, height 750): first footstep 10:41:18 at
  (-1822056341,-1205457328, 751).
- pid 21192 (10:58 today, height 600, the char-select test): first footstep
  10:59:04 at (-1822056340,-1205457327, 601) — then **/spawn at 10:59:53**
  (map (+1,+5), walked across the seam to map (-6,0)), then walked the cave at
  (+88,+88) at 11:00:58 (map (+35,+28) = the station grid). One trail proving
  BOTH: where you spawn AND that the cave needed a 325M-block teleport.
- pid 3480 (yesterday, height 750): footsteps at (-1822056341,-1205457327, 751).

The map center = only the /spawn TELEPORT target. The v24.31 (0,0) and
v24.39 (+88,+88) cave centers were only reachable via /spawn.

## The fixes (plus.c)

1. **PM_DBG_CX/CY = 325427308 / 942026321** (the anchor in the sdx/sdy
   convention `(u32)x - 2^31`; world (-1822056340,-1205457327)). The cave is
   CENTERED on the spawn: the player materializes mid-cave at world entry —
   the 16x4 station grid 45-70 blocks north, the color chart 78 south. The
   anchor is 325M blocks off the +2^31 seam → the v24.39 seam fix KEEPS (the
   v24.31 straddle was a (0,0)-center problem, not a spawn-area problem).
   Sites: the defines (~1963), pm_dbg_stamp_column header (~3496), the
   mode-4 writer block comment (~3625).
2. **Per-digit station number colors** (pm_dbg_station_vox ~3481): the tens
   digit dark (30,30,30), the ones gray (170,170,170), single digits dark —
   the old material-color+80 scheme made 2-digit numbers read as one blob.
3. Armed line → "plotme armed v24.42"; both mode-4 slogs updated (the
   persistent one now documents the centered cave + per-digit colors; the
   one-shot slog de-staled from the v24.31 "specimen cubes" text).
   Modes 0/1/2/3 untouched (PM_DBG_* are mode-4-only).

## Test steps

1. Panel Play with world type matdebug → the player materializes INSIDE the
   cave at world entry (no /spawn needed). First footstep in plus.log should
   sit within ±80 blocks of world (-1822056340,-1205457327).
2. The station numbers read dark-tens/gray-ones (e.g. "12" = dark 1 + gray 2).
3. Pads + the RGB chart as before.
4. The leaked-chunk/rendering investigation stays OPEN pending the user's
   next report (no fresh evidence in the current logs — the v24.39 seam leak
   class is gone with the cave no longer at the map center).

Doc row: docs\mixed-world-flatpatch.md, `v24.42 (build B6324E93, ...)`,
placed right after the `char-select-real-flow-2` emu row.
