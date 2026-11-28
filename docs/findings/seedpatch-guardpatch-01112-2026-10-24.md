# Seedpatch + timeout patch "didn't work on 0.1.12" - root causes (2026-10-24)

## Verdict: NEITHER was a 0.1.12 signature regression. Both were deployment/
## arming bugs that also affected 0.1.11.

## 1. Timeout patch (guardpatch): never armed on the CUSTOM leg
- GameService.cs arm block (line ~1314): `launchMode == "emuHosted"` ONLY -
  the local custom leg ("emu") deleted guardpatch.txt at launch
  ("guardpatch: cleared (not a custom-hosted launch)").
- Live proof (run-mitm\speedhack.log): the 23:48 session [10588] (custom,
  0.1.12) shows "seedpatch armed" but NO "guardpatch armed" line and zero
  guard patch lines; every custom-hosted session (03:11..20:40) shows
  "guardpatch armed" + all 9 sites (server_silent x2, reconnect x2,
  login_timeout x2, not_responding, repl_pause imm + jl->jmp).
- The 0.1.12 guard signatures ARE intact (sigscan01112: all 6 rows
  byte-identical) - they just never got armed outside emuHosted.
- FIX: arm condition now `launchMode is "emu" or "emuHosted"` (custom +
  custom-hosted; domainpatch stays emuHosted-only). Requirement: patches
  only on custom & custom-hosted legs.

## 2. Seedpatch zone1/zone2: the dev panel injected a STALE DLL
- speedhack.c gained zone1b/zone2b rows (0.1.11 b-variants, `81 C6 C8 D2
  71 D7` / `81 C1 47 B7 D4 3C`) at the 0.1.11 resig; the rebuild landed in
  CWO\tools\speedhack-x64.dll + CWO\WollayClient.Blazor\speedhack-x64.dll
  (447,649B, 10/24 15:33, sha 5B9609FA... - the one the DEMO exe embeds).
- BUT run-mitm\speedhack-x64.dll (what the DEV PANEL injects on Play) was
  the 03:46 AM build (447,137B) WITHOUT the b-variant rows. Binary scan:
  old DLL has zone1/zone2 a-variant patterns only; new DLL has both.
- Live proof: 0.1.10 sessions (80efc087, 03:11-04:40) hit "zone1/zone2
  d771d2c8/3cd4b747" (a-variant rows). ZERO zone lines in ANY 0.1.11
  (6b72ef65, 16:29-20:40) or 0.1.12 (854fba2e, 22:41 + 23:48) session -
  no session EVER logged zone1b/zone2b (the game-01111-resig finding's
  "the new rows hit" claim was from the FILE scan tool, not live; "both
  already in the table - no rebuild needed" conflated the .c source with
  the deployed binary).
- FIX: copied CWO\tools\speedhack-x64.dll -> run-mitm\ (447,649B,
  5B9609FA..., verified). Applies at the NEXT game launch (running games
  keep their in-memory copy).

## 3. Seedpatch tier-4 status on 0.1.12 (works, with one open risk)
- 0.1.12 sessions DO fully patch: T1 17/17, macro 4/4, zone3-7 5/5,
  perm 32 rows x 18 copies = 602 hits ("seedpatch first scan done,
  hits=602" for both 22:41 and 23:48). 0.1.11 was 15 perm copies.
- The 3 EXTRA copies on 0.1.12 (rva 0x52EE98/0x52EF98/0x52F098, 256B apart,
  patched in the SECOND scan pass ~400ms after the first) existed with
  STOCK bytes at second-pass time in BOTH sessions -> they materialize
  during game boot, BEFORE the DLL patch. If those 3 .data families feed
  the visible world via boot-time derived state (d18 selectors), the
  reseed is partially stock on 0.1.12 = the likely visible symptom if the
  world "looks stock" even after the DLL fix. WATCH: if the world is still
  stock on the next custom session (all sites patched incl. zone1b/zone2b),
  the next RE round targets the 0.1.12 derived-state (b18/d18) sites.
- Also note: attach of the speedhack DLL can run MINUTES after game start
  (23:48:54 attach for a game started 23:45:19) - any world state built in
  that window is stock. The 22:41 session attached +16s, so this is not
  deterministic; injection timing is worth a look if symptoms persist.

## Other fixes shipped in the same rebuilds
- OverlayForm.cs FollowGame(): OCCLUSION GATE inserted after the
  `gw/gh < 100` check - probes 5 interior points of the game client rect
  via WindowFromPoint (skips our WS_EX_TRANSPARENT surface); a foreign
  top window at any point = occluded -> hide after 2 debounce ticks
  (~500ms), show immediately when clear. Focus loss alone (game unfocused
  but unobstructed) keeps the overlay visible. Uses new IsGameOwned(pid ->
  cubeworld process name) so game-owned dialogs/console don't count as
  foreign. Existing IsIconic hide + GW_HWNDPREV re-pin unchanged.
- Ladder018.Create01111.cs SELECT block: char-screen ROSTER CLICK is now
  SILENT (no pre-intro trio re-serve - live 23:45 proved the re-serve makes
  the client re-fire the click every ~1.5s forever and blocks the
  self-commit); 30s same-idx dedupe with lastSelAt + pendingSelAt refresh;
  the client self-commits ~3s (0006[1]=1, no 0001, no cmd) and the commit
  detector serves the world entry. Old 0002[3] selReq shape and the
  wasWorldRouted in-world path unchanged.

## Deploys
- run-mitm\speedhack-x64.dll = current build (447,649B, 5B9609FA...).
- run-emu emu republished (Ladder018 silent-select fix).
- Demo exe rebuilt + smoke-tested (diag 200 4s, / 200) + deployed to
  Downloads\CWOE\cwoe.exe: 208,364,354B, 23:53:50, sha
  DEB70CDC657D675A23E38FFC133681BA4A549B378C43495058781BE1C28B56AB,
  restarted sticky 5281 (diag 200 2s, GET / 200).
- wollay.win publish STILL HELD for user go.

## CWO+ (dev panel, run-blazor, port 5280) — same fixes deployed
- Panel app republished (plain Release self-contained, NO demo flags ->
  panel-publish) + robocopy /E /XO into run-blazor (state files untouched);
  panel restarted pid 17168, sticky 5280, diag 200 in 4s, sign-in ok,
  WollayClient.Blazor.dll 749,056B 23:56 build (carries the guardpatch
  emu|emuHosted arm fix). run-blazor root + run-mitm DLLs verified current
  (5B9609FA...).
- OVERLAY: CWO+ spawns CWOO.Overlay.exe as a separate process; the spawn
  search resolves <root>\publish-overlay\CWOO.Overlay.exe FIRST — that
  dir was refreshed with the occlusion-gate build (CWOO.Overlay.dll
  61,440 -> 62,976B, 23:57). Without this step the occlusion fix would
  never have reached CWO+.
- CWOL+ distributable deploy-cwolplus\publish refreshed (app + DLL;
  its old DLL was the 324,927B 10/22 pre-guard/pre-seedpatch build) and
  cwol-plus.zip rebuilt from it: 56,008,637B, 398 entries (same count as
  the original), speedhack entry 447,649B, panel dll entry 749,056B.
  Previous zip kept as cwol-plus.zip.bak.
- Cookbook updated (docs\UPDATE-COOKBOOK.md): new section 4b documents
  the CWO+ panel/overlay/distributable deploy as a mandatory step after
  any GameService/overlay/DLL change.

## Retest (next Play after game restart)
1. speedhack.log must show: "guardpatch armed - first scan" + 9
   guardpatch lines, "seedpatch: zone1b ... @ ..." + "zone2b ... @ ..."
   lines, perm 32xN lines.
2. game.log: "SELECT char[N] ... roster click, char screen - armed,
   staying silent" -> ~3s -> "select commit (slot N) -> serving world
   entry" -> "entering world ... -> world steady".
3. Overlay: focus another program with the game still visible -> overlay
   STAYS; bring a window in front of the game -> overlay hides ~0.5s;
   move it away -> overlay returns instantly.
4. If the world still looks stock with all patches hit: the 0.1.12
   boot-materialized .data perm copies (section 3) are the prime suspect
   for the next RE round.
