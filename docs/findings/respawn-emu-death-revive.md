# Respawn implemented (emu-respawn-1, build 7307B7BF) — death detection + DEATH-REVIVE re-push

**User ask:** "also please make respawn work. check what the real game expects."

## What the real game expects (0.1.12 client RE, cubeworld-avx2.dll)

Death is **client-local** and the death screen is **draw-only**; the client waits for the SERVER to push revival. The respawn keypress is **wire-silent** — no client request will ever arrive, so the emu must detect death and serve revival proactively.

Evidence chain (bigfunc.asm / text12.asm):
- Mirror `0x18019953F` copies staging→slot0 unconditionally: bigfunc.asm L3771-3781: `vmovss DWORD PTR [r15+0x443ad4],xmm0` (staging HP ffa6544 → slot0 HP) and `movzx eax,WORD PTR [r15+0xffa6594]` → `mov WORD PTR [r15+0x443aa8],ax` (staging state → slot0 state).
- Record ring: arena+0xFFB8B70, 32 slots × 0xA0, type at +0x0 valid [2..0x22], 33-entry jump table at **0x1804AC42C** (targets table-relative; extracted from the DLL PE, .rdata; verified bigfunc prologue at RVA 0x195360).
- **Type 0x16 → handler 0x18019C2E3 = the respawn anchor initializer**: record +4/+8/+0xC = player entity key, +0x40 = packed i16 X|Z → writes entity +0x11B1C=Xf, +0x11B20=Zf, +0x11B24=0, **+0x11B2C = timer 6000.0f** (bigfunc.asm L6277-6321).
- Type 0x1D (handler 0x18019B3CA region) = the 0x75-death-state clear record (matches slot+0 vs wait-flag pair fe098aa/fe098ac, clears state 0x75 + 443AC0 — bigfunc.asm L5500-5513).
- Per-frame respawn tick 0x180155DD0 (duplicated at 0x180191641): while HP≤0 && timer>0 → state pinned 0xB2, timer −= dt, anchor point copied into the entity target position (+0xB4/+0xBC).
- **Conclusion:** revive = served records refilling staging HP>0 via the mirror → the rejoin-rescue world re-push is the correct, PROVEN vehicle. A hand-crafted 0x16 wire record was REJECTED (tag→ring-type mapping unverified; the v24.34 record-injection crash is exactly that risk class). No 0x0016 wire record exists in ANY captured template set (scanned ladder018/select/create + ladder01112) — the real server sends it only after death, and no death occurred during captures.

## Wire evidence (2026-10-25 freeze census; 321 freezes over ladder-capture{,.old}.log)

Masked sig = hex with ticks [4:8]/[24:28] zeroed. Results in `C:\Users\User\AppData\Local\Temp\opencode\freeze-{records,stats,diffs}.txt` + `freezes-{old,current}.txt`:
- **Death tails: unbroken frozen steady uploads 325s..1331s** — :53435 22:11 n=9512 len=236; :53435 18:48 n=184824; :51956 19:46 n=90056 (len grew 212→232 = a nearby-entity 2494 group, NOT a death marker); :52815 17:43/17:51; :60506 705s; :49356 1213s; :54316 353s. All end with the user quitting.
- **263 RESUMED freezes = menu/pause hitches ≤248s** (238 <90s); the :63788 resumed control freeze is record-shape-identical to death freezes → **no wire-side death marker exists; duration is the only separator**.
- Threshold picked: **270s** (22s above longest menu pause, 55s below shortest death tail).

## The implementation (Ladder018.cs only)

- `Ladder018.cs` L48 (const): `const double DeathFreezeS = 270;`
- `Ladder018.cs` LState (~L100): new fields `frozenSig`, `frozenStart`, `frozenCount`, `deathRevives` with the census comment.
- `Ladder018.cs` OnClientPacket steady path (~L448-497): the death block — quote: `if (st.deathRevives < 3 && frozenS >= DeathFreezeS + 60 * st.deathRevives && !SimOff() && !CarriesRejoinManifest(d) && !st.entryActive && !st.resendActive ... && !File.Exists(respawnOffCtl))` → logs `DEATH-REVIVE #N` and fires `RescueScripted(st, key, ep, udp, $"death revive after {frozenS:F0}s frozen", st.ratePerSec)`. Re-arms on stream resume; retries every +60s cap 3 per frozen run.
- `Ladder018.cs` MaskedSteadySig helper (~after CarriesRejoinManifest): `return s[..8] + "00000000" + s.Substring(16, 32) + "00000000" + s[56..];`
- Kill switch: `run-emu\pm-respawn-off.txt` (checked only when the threshold is reached — no per-packet I/O).
- Known false positive (documented): a >4.5-minute ESC-menu pause respawns the player at the world entry point. None observed in the census.

## Warnings cleaned (pre-existing, zero behavior change)

- `EmuCore.Transforms.cs` L12/L19: `SWAP_PAYLOAD_IDS`/`RENAME_SELF` const → `static readonly` (debug switches keep working, no CS0162).
- `EmuCore.cs` L144: `appearPushLog = 0`; `Ladder018.Sheep.cs` L54: `loggedPos = false`; `Ladder018.Create01111.cs` L88: `preIntroServed = false`.

## Build / deploy / doc

- Build: `dotnet build -c Release` → **0 warnings, 0 errors**.
- Deploy: `run-emu\WollayEmu.Game.dll` = **7307B7BF** (SHA256 7307B7BF3C34FA90ACFEB6EC8868EF630573A48D9C2D61E7A5F0F93E9DDE79B0), hash-verified against build output; emu was not running → applies at next emu launch. plus.c v24.39 (B40D67B3) untouched; all 7 tracked DLL copies remain v24.39.
- Doc row `emu-respawn-1 (emu build 7307B7BF)` appended to `docs/mixed-world-flatpatch.md` after v24.39.

## User test steps

1. Launch as usual (next emu relaunch picks up the new DLL).
2. Enter the world, die once, **wait ~4.5 min on the death screen** (pressing the key sends nothing by design — the client waits for the server).
3. Expected: game.log logs `DEATH-REVIVE #1: steady upload frozen 270s unbroken ... -> scripted world re-push`, then the player revives at the world entry point.
4. Kill switch for the feature: create `run-emu\pm-respawn-off.txt`.
5. Still pending from before: matdebug v24.39 retest (walk-through cubes = the non-solid material set) + gallery v24.38 retest; after both: REAL-mode re-arm + cwoe.exe republish (payload still v24.36).

## Key files

- `C:\Users\User\Desktop\EXPERIMENTS\CWO\CWO\WollayEmu.Game\Ladder018.cs` — detector + revive (L448-497), MaskedSteadySig, LState fields, DeathFreezeS const.
- `C:\Users\User\Desktop\EXPERIMENTS\CWO\run-emu\WollayEmu.Game.dll` — deployed build 7307B7BF.
- `C:\Users\User\AppData\Local\Temp\opencode\freeze-records.txt` — all 321 freezes with parsed record inventories (the no-marker proof).
- `C:\Users\User\AppData\Local\Temp\opencode\bigfunc.asm` / `text12.asm` — the client RE (mirror, ring, jump table, respawn tick).
- `C:\Users\User\AppData\Local\Temp\opencode\pe-tables2.ps1` / `scan-templates.ps1` / `freeze-stats.ps1` — the analysis scripts (reusable for the next verification pass).
