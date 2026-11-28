# 0.2.1 MOB SPAWNS: WHAT BLOCKS THEM (2026-11-03, round 191)

## CONFIRMED: the spawn packets were being sent too early
The mob type **32537** (a 7-8 strong pack) appears in **24 templates** of the tape-derived world set.
Three of them landed in the **scripted 27** phase — `p0020`, `p0021`, `p0025` — which the ladder
fires on a timer right after `f004` accept, i.e. **before the client has loaded the world**, so the
client drops them. The other 21 were already in the steady cycle.
ACTION TAKEN: copied the three scripted spawn packets to the end of the template list
(`p2861..p2863`) so the steady cycle re-serves them once the client is in-world. Template count
2860 -> 2863.

## STILL NO MOBS — and the new blocker is the tape LOOP
Launched the client against the replayed world and watched `run-emu/game.log`:
```
LOOP 127.0.0.1:52410: tape end -> steady tick 200 (wire tick 18862, pacing re-anchored)
PACING would-wait 316ms  (#18801, live 18890) - answering anyway
PACING would-wait 2967ms (#18951, live 19040) - answering anyway
c>s f0 06 close (18s later the client sent CLOSE)
```
The client ran ~40 s, the tape hit its end, the emulator **rewound to steady tick 200**, and the
client closed ~4 s later. A backward tick jump is the most likely cause (the client treats it as a
desync). Pacing also drifts badly: `PACING would-wait ~3000ms` means the replay is ~3 s behind the
client's live clock at that point.

## WHY MOBS STILL DID NOT SHOW even while the stream was live
Not yet proven. Candidates, in order:
1. the spawn record set is incomplete for the client (the 3-field signature 0x0D7/0x0E5/0x13E may
   need the world/zone id records that the ORIGINAL packet carried alongside a different block set);
2. the mobs sit outside the view distance of the replayed player position;
3. the client only accepts a spawn for a slot it has already seen in the world push manifest.

## THE NEXT THREE CONCRETE STEPS
1. **Stop the loop-back desync**: make the emulator continue ADVANCING ticks past the tape end
   instead of rewinding (`LOOP ... -> steady tick 200`). Env knob already exists: `WOLLAY_LOOP_FROM`.
   Verify the client survives past the tape end.
2. **Verify spawn delivery on the client side**: enable the client's creature diagnostics
   (`%LOCALAPPDATA%\Wollay\CubeWorldOmega\diagnostics\creatures-*.txt` is written on visibility
   transitions) during a replay and check whether slots for type 32537 ever appear. That distinguishes
   "packet ignored" from "entity exists but is off-screen".
3. **Only if (2) shows the packet is ignored**: decode the FULL record set of one spawn packet and
   compare it against a non-spawn 1200 B packet, field by field, to isolate the world/zone id records
   the spawn needs.

## ASSETS READY FOR THIS
- `run-emu\ladder018` = tape-derived world set (2863 templates, client-id lane normalized).
- `run-emu\ladder018-canned` = the previous canned world set (rollback).
- `CWO/tools/make_ladder_set.py` = .hex -> ladder set (with `--cliid`, `--lead`, `--start`, `--count`).
- Tape `rec-20261103-150048` = full session incl. character select + the 32537 mob pack.
