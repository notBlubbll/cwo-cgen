# E respawn: archived stock locations and two-client CUSTOM verification

## What the original 0.2.5 game does

The E/interact action on the death screen sends command **11** with a fresh serial. AVX2 `0x18A99B..0x18AA41` checks the local player's exact zero life, then writes `mov byte ptr [r15+0x102952a0],0xb` and increments `[r15+0x10295358]`. [Fall/respawn transport](025-native-fall-report-and-respawn.md) identifies those C2S words as `0x10E` and `0x13C`. They contain no player-selected destination. S2C returns restored life, a position correction, and its revision.

Two archived gameplay exchanges were decoded in bounded windows of `run-mitm/dtls-plain.jsonl`. Distances below are horizontal, measured from the last uploaded position immediately before revival (a dead actor can settle slightly after the original zero-HP event).

|Original server reply|Last uploaded XY|Corrected world XYZ|Distance|
|---|---|---|---:|
|S2C `9942`, final fragment near byte `4686784101`, following `rx-session.jsonl:20438`, `[270, 1, "0b000000"]`|1834904900.5905, 1347803169.5726|1834905000, 1347803032, **0**|169.73 voxels|
|S2C `607370`, final fragment near byte `5001004150`, following `rx-caelsen2.jsonl:6499`, `[270, 1, "0b000000"]`|3135260274.3984, 2512585777.9078|3135260296, 2512585944, **0**|167.49 voxels|

Both destinations are the exact centers of 3×3 unnamed selector-3 squares in the unchanged stock generated cell fixtures. They are **not** the nearest outer tile of either square. Heights were left to the client's real terrain solve. In the second exchange the next acknowledged client upload put the actor at `(3135260291.5, 2512585942.5, 593.89999)`. The samples do not prove a stock multiplayer rule for respawning beside another person.

The ordinary minimap already draws **`icon-death.cub`**. A received positive→zero HP transition captures the actor's XY; once alive, returning within **20 horizontal voxels** removes the marker. It also expires after **five minutes from death**. This is separate from the eight mission pins and is not a 3-D gravestone. [Both native backends, capture inputs, render/clear paths](025-native-death-map-marker.md). Reconnecting into an already-dead state does not prove the engine will recreate an earlier icon.

## Local CUSTOM behavior tested

The former E handler always used the character-creation Origin. The updated handler records a fatal fall or enemy hit at its accepted world position in the same storage operation as zero HP. It withholds revival until the peer receives the zero life word. If another real living player is in the same 96-voxel neighborhood and gameplay layer, E selects the nearest and revives one voxel beside them. Other players' HP, gallery actors, virtual players and pets do not grant a destination. The recorded death remains distinct from the revival position; retries do not award life or correct position twice. SuperSave gameplay remains private.

The independent `verify_respawn_udp.py` fixture launched a separate real local game-server process and used two disposable protocol clients on loopback. A cemetery zombie killed the first player. With the zero-HP word deliberately unacknowledged, E did not revive. Retrying the same serial after its receipt restored **500 HP**. Death was `(2147484890.5,2147486504.5,610)`, the living peer was at `(2147484890.5,2147486534.5,610)`, and the revival was `(2147484891.5,2147486534.5,610)`. A late corpse-position upload did not rewind movement; the independent observer saw the correct position and HP. Release tested: `b81a3b5cccd9f2385d8bbdc81ce6a44e08152db3a189b4b5380757fea02aa402`. Stock marker rendering was verified in native code; this UDP run did not photograph the icon. [Sampled selector-3 terrain witnesses](025-irawen-survey-and-boulder-encounter.md).