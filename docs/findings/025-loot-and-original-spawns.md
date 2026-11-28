# 0.2.5 stock observations: loot provenance and original actor locations

**Found four player-originated ground drops and three pickups of those same items. No recorded monster defeat, opened chest, or completed daily quest could be matched to an item award.** The supported loot table for each of those three sources therefore has unknown item, quantity, quality, owner and odds. There is no new death-, chest- or quest-reward hook to integrate into CUSTOM. The existing native ground/bag transfer already handles the verified operation.

[Full machine-readable observations and original positions](025-loot-and-original-spawns.json). Reproduce from the workspace root:

```powershell
python tools/loot_observations025.py run-mitm/dtls-plain.jsonl --output observations.json
```

Add `--raw` to include row transitions, hit/contact records, visible actor departures, action serials and contiguous intervals. The exporter reads local protocol-27 gameplay only, in bytes `[4673041918,5570993698)`, reassembles each transport group and validates record lengths. `025-loot-and-original-spawns.json:6–8`: `"s2c": 1112641,` / `"c2s": 1151496`. This is a six-stream sample with six discontinuities in the longest server stream, not all stock gameplay. Each direction's state is reset at each sequence gap. An unavailable field remains null; a later partially populated item cannot by itself recover a quality or item roll.

## What actually changed hands

All the following are stream 2709383931; offsets in the JSON identify the final fragment of each client request and server reply. A verified transfer needs a command ACK, bag change and matching ground item in the same reply. A pickup additionally needs the expected event, action serial and destination bag slot. Each pickup below matches an earlier manual drop by stream, item, XYZ and ground slot. No particular player's exclusive loot rights follow.

| Inventory source | Server drop / pickup sequence | Quantity and destination |
|---|---|---|
| Iron axe, seed `0x5a0cedb2`, bag 2 | 582381 / 582398 | One to ground slot 2 at `(2118149592,2316435335,646)` and one back into bag 2. Positive control: C2S 604928 verb 5, C2S 604951 verb 3. |
| Iron mace, seed `239602441`, bag 1 | 613694 / not matched | One to ground slot 0 at `(2118148611,2316430843,786)`; proximity to a village is not a shop reward. |
| Iron axe, seed `1240716366`, bag 2 | 617586 / 617734 | One to ground slot 1 at `(3135260292,2512585941,593)` and one back into bag 2. |
| Dewdrop, bag 21 | 690529 / 690676 | One to ground slot 1 at `(3135260290,2512585942,593)` and one back into bag 21. |

## What did not establish a loot source

- **Mob combat:** 591 controller contact reports, 603 result-ring observations (including post-gap cursor-tip witnesses), 28 positive player hits with a bound, identifiable world target. Mole `(1791899,1316214,2,100)`: server 8624 at byte 4684647944 applied `1.2914426`, HP `519.4707 → 518.1793`. Lemon beetle `(3035211,1205456,1,96)`: server 1092808 at byte 5461547073 applied `6.4781876`, HP `564.1050 → 557.6268`. Minimum measured HP on these targets in the bound results was 448.4119 and 512.8267 respectively. The scan also checked 687 hostile/resource departures; none supplied a validated terminal hit or positive-to-nonpositive transition of the same living actor. Exiting interest, changing slots or disappearing with unknown HP is not proof of a defeat. `025-loot-and-original-spawns.json:83–86`: `"living_to_nonpositive": 0,` / `"actor_departures": 687,` / `"terminal_observations": 0,`. No zero-drop chance or denominator can be inferred.
- **Chest/POI:** at byte 5299955807, S2C 919995 publishes a present `0x1f` chest, tile `(194253492,77149188)`, but no established XYZ or contents. Both chest fixture types (`0x1f`, `0x34`) pass the 0.2.5 AVX2 type test at `0x193D55..0x193D6C`; this path posts verb `0x1a`, the fixture identity, and increments the action serial (`0x193DB6..0x193DD8`). There were no matching fixture-use commands `0x1a/0x1b` in the reconstructed command transitions. No chest-to-bag or chest-to-ground award is established.
- **Guild daily:** S2C 859929 event `0x23`, C2S 896764 travel to `(2005496,3336149)`, S2C 864614 event `0x1c`; another offer at S2C 870933. The travel reply has no item award or bag mutation. Offers, map icons and travel do not prove a Dark Troll defeat, a daily completion or its payout.
- **Unattributed ingredients:** 36 distinct stream/tile/ordinal/item observations with known cell and unset absolute XYZ: 12 dragon root, 9 mushroom, 8 mana orchid, 5 heartflower, 2 shimmer mushroom. These are streamed map placements, **not** 36 recorded reward rolls. Their source, quality and ownership remain unknown. The native item catalogue supplies names; the native equipment rows and procedural visuals describe an actor's gear, not what its server will drop.

## Original mob positions

`original_locations` records **609 stream/identity/form profiles**; **514** had a pending server position, **487** had a separately witnessed AI home (overlapping groups). Among pending positions, **160** were hostile type-1 profiles comprising **149 distinct `(model, X, Y)` observations across 24 models**. Other records include townspeople, neutral animals and resource objects; they are not counted as hostile spawns. All 514 pending positions lie in their associated native 1024-unit identity cell. A later terrain-solved or moving position is reported separately as `first_grounded`; it is not substituted for missing initial coordinates. Example original world-unit records:

| Actor / identity | Pending XY or independently reported home | First observed grounded XYZ |
|---|---|---|
| Mole `(1791899,1316214,2,100)` | `(1834904917,1347803285)` at byte 4682167611 | `(1834904917.5,1347803289.5,762.75)` |
| Lemon beetle `(3035211,1205456,1,96)` | `(3108056410,1234387066)` at byte 5419845474 | `(3108056415.752,1234387063.723,662.810)` |
| Zombie `(3061777,2453696,1,567)` | AI home `(3135260152,2512585608)` at byte 4990330146 | `(3135260159.542,2512585619.507,536.910)` |

These are the server's observed choices on the recorded worlds. The master terrain seeds and general spawn algorithm were not established; importing these coordinates into arbitrary CUSTOM seeds would not reproduce their locations.