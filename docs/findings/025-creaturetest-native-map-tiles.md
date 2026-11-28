# Local 0.2.5 creature gallery: stock minimap and full map

**Superseded by the original-baker integration:** `895E…` dispatched gallery jobs directly to the mesher. The current module executes the stock baker and adapts its physical-terrain staging data at its original mesh submission. See [gallery controls and genuine baker proof](025-gallery-original-baker-controls.md).

**Result:** the gallery uses the physical terrain to generate the CPU tile consumed by `world_map::draw`'s original mesher. CWOO no longer paints a gallery map. No game, panel or remote service was operated for this verification.

## Native path

At c5c08b24 both initial and refresh jobs call the same map terrain baker: AVX2 `4C1FC8` and `4C24DD` → `4A1CE0`; baseline `4905E8` and `490AFD` → `46FB20`. Each stock baker ends its successful terrain pass by handing its 37×37 padded height grid and 80 RGB layers to the native mesher with window `(2,2,32)`: AVX2 `4AF83C` → `4B0AE0`, baseline `47DAAD` → `47ED40`. The workers already initialize the staging tile and own the mesh handle, publication, synchronization and retry. Only the local creature-test terrain mode supplies different bake data. The provider returns the stock mesher's success/failure to both jobs.

`CWO/tools/creature_map_tiles025.h:109–111`: `return stock_map_bake025(map, tile, x, y, lod, mask);` / `gallery_map_tile(tile, x, y, lod, mask);` / `return stock_map_mesh025(map, tile, 2, 2, 32);`. `CWO/tools/creature_terrain025.h:57–63`: `static unsigned creature_test_top(unsigned x, unsigned y, unsigned *height)` samples `creature_test_step` and falls back to `creature_test_floor`. A bounded integral over the physical top RGB and height implements area sampling at all LODs 1–64, including numbered inlays, the blank five last slots, the surrounding plain and tile borders. Native ambient shading still runs. The gallery has no stock procedural terrain POIs or vegetation icons. Player/party, replicated entity and selected pins remain inputs to the stock draw call, including while panned.

`CWO/tools/map_reveal025.h:58–62`: `revision ^= 1ULL << 61;` followed by `stock_map_draw(...)`. A gallery provider revision is distinct from the normal terrain revision; the former overlay acknowledgement no longer suppresses a draw. The old WebView renderer, polling timer, embedded JavaScript and shared atlas publisher were removed. `CWOL/Components/Pages/Overlay.razor:13–14`: `/* Older CWOO hosts can still have their former gallery canvas in the page. */` / `canvas[aria-label="Creature test world map"]{display:none !important}`. The new CWO+ never opens the old PID-scoped map, even if an older overlay executable is still around.

## Offline proof

- `CWO/tools/tests/creature_terrain025.c`: every full-resolution column was compared with the physical writer and surface paint, including all 203 stands and labels, the five empty slots, area-filtered LODs 1–64, padded seams, the ±world endpoints, correct mesh-pool retry and ordinary-mode passthrough. The existing changed digit orientation (including the literal #191 glyph) is preserved.
- `CWO/tools/tests/native_gallery_mesh025.py`: validated both shipped PEs' initial/refresh bake calls and final mesher calls. Executed the actual unmodified **baseline** CPU mesher and its native shading offline under Unicorn, on 166 production-format gallery tiles. **169,984 top cells**, **30,044 side quads**, all seven power-of-two LODs. Checked output indices, surface heights, non-transparent rendered colors and preserved aisle, ink and cap RGB. The fixture stops before GPU publication. AVX2 call/layout verification is static: Unicorn 2.1.4 does not execute the AVX2 shader's `vbroadcastss` instruction.
- `CWO/tools/tests/map_reveal.c`: 126 stock-draw handoffs across HUD/full screen, nine yaw angles, seven LODs, panning, full marker inputs, unchanged exploration-save bytes and revision behavior. `CWO/tools/tests/movement_step.c`: sustained walking, swimming/flight and buoyancy regression passed. No GUI visual verification is claimed.
- Both builds succeeded. Optional old-overlay-host compatibility is included in the rebuilt **CWOO web host assembly**, not just the overlay executable. The staged artifacts were checked for removal of legacy IPC and timer/script resources and for presence of the old-canvas selector.

## Staged artifacts (not deployed)

| File under `%LOCALAPPDATA%\Temp\opencode` | SHA-256 |
| --- | --- |
| `gallery-native-map025.dll` (CWO Plus) | `895E992C577B2B82E012DC698C0F974C355BB175B7ED2D0FD9304E9F1BB53DAE` |
| `native-map-overlay025\CWOO.Overlay.dll` | `AE866347B55C30E8C7B1EDE798DFF9712FADBE3A23C7170724BC99322C74271F` |
| `native-map-overlay025\CWOO.dll` | `1331983E4E8FE5B9B6A5D3794D31AA3A2286416C22BE6D737E37C8697F7AD091` |

To repeat the CPU geometry check, compile `CWO/tools/tests/creature_terrain025.c` with `gcc -O2`, run the fixture with an output `.bin` path, then run `python CWO/tools/tests/native_gallery_mesh025.py <c5c08b24/cubeworld-baseline.dll> <tiles.bin>` with `pefile` and `unicorn` installed; keep its AVX2 sibling next to the baseline DLL. The Plus artifact used `gcc -O2 -shared -Wl,--no-insert-timestamp`, and CWOO was built from `CWOL.Overlay/CWOL.Overlay.csproj` in Release.
