# USA memory and menu parity

## Extended heap and engine limits

The game uses the same allocator logic on both discs. The start-up probe is 208 bytes and its final free returns
at the same relative offset, so the shared hook keeps its large requests on the retail heap. The 13 terrain
builder functions retain the same contiguous range and allocation sites. Both releases use the same shadow,
resource-cache and AI state fields, with the base addresses supplied by the disc profile.

Four Windows Surdana runs loaded the native Slot 5, moved Rynn and quit cleanly. In extended heap mode, an
artificial 14 MB retail limit forced the guest heap above 32 MB after the startup probe. Both builds committed
additional pages on demand. In terrain pool mode, both installed the pool and used it for terrain allocations.
The shadow test produced the same squared distances with a 3× factor, and setting the AI run cap to 24 raised
Surdana's native limit of four on both discs. Private logs are under `build/harness/native-menu-mouse`.

## Shared Modern title and HD textures

Both Windows builds displayed the Modern title, scanned the local native card, found Slot 5 on page 2 through
Continue, and entered Surdana. The native Options executor and slot scanner share the profile's screen and widget
hooks. The USA build also opened the native Options screen from the Modern title. The D3D11 renderer logged
completed HD texture replacements during the Surdana replay on both builds.

## Shared Modern pause, Save and Load

Native Save and Load share the four-entry layout, thumbnail requests, and card-queue calls on both discs. The USA
Save screen lacks the PAL level-change mode field, so its profile leaves that field unset. The native save guard
uses the failure property from each disc. A USA test card with an incompatible pack record was refused using
property `0x103`, and the load screen stayed open.

Both Modern pause screens showed two Surdana quest records and health at 100/100. The pause reader uses the disc
profile's stats, quest and screen addresses. Both Windows builds changed to page 2, displayed a thumbnail and
loaded Slot 5 from the Modern Load screen, overwrote Slot 5, and created Slot 6 from the Modern pause menu. A second
replay loaded Slot 6 from inside Surdana and confirmed Quit to Title without exiting the application on both discs.
Each run used an isolated copy of its native card.

## Frame pacing

Both builds use the shared worker and simulation timing hooks, with the player motion flags at `+0xab0` on PAL and
`+0xaac` on USA. The graphics worker's SleepThread call resolves to the USA SDK stub at `0x4bd340`. The neighbouring
candidate in the function map calls a different syscall. The worker's graphics commit and sleep return sites retain
their relative offsets.

Six D3D11 runs loaded Surdana, exercised forward movement and a jump input, and exited cleanly. The engine's timing
audit measured approximately 33.33 ms at 30 FPS and 16.67 ms at 60 FPS on both builds. With VSync and the host limit
off, uncapped world updates exceeded 150 FPS on both builds. The private `*-cadence-*` folders hold screenshots and
timing logs.

## Scene camera, ambient occlusion and Ravenshold

The shared scene camera translates native entry points, its world-view data, and the render world's return site.
The GS receives the same phase IDs for world rendering, previews, water and GUI on both discs. Both D3D11 builds
reported successful HBAO and SSAO passes in Surdana and shut down cleanly. These tests covered the core scene camera
and depth-based effects. Object motion, scene-model export and DLSS still require their own migration and tests.

Both Windows builds also started a fresh card with the harness directing the first level load to Ravenshold.
The replays reached the mounted player and flew toward the harbour at 60 FPS. This exercised the later level's
resources and flight without relying on a save converted from the other disc.

## Custom native command bindings

Both Windows discs used isolated input files to replay `CMD:0x403a` and the stock keymap binding `ACT:0x0e`.
Both variants raised and released the current scheme's Quick Inventory bit. The first binding equipped the
dagger marked as a quick item. A separate `CMD:0x4011` binding sent Jump press and release to the native callback
at `0x131fa8` on PAL and `0x131f48` on USA, with a successful callback return on both edges. Both discs exited
cleanly. Breaths, wheel cycling with several items, and controller gestures still need paired play tests.

## Recovering from the last bow shot

The paired native bow updates call the shot completion routine at the same two offsets. USA uses `0x211300`
for the no-arrows handler and `0x305398` for completion. The attack bit stays at player `+0x94`, and the left
holder and motion words move from `+0xe90` and `+0xab0` to `+0xe8c` and `+0xaac`.

Both Windows runs picked up and equipped the native Short Wood Bow. For the last-arrow replays, a copy of
each native save was reduced to one arrow. Both replays read one arrow before the shot and zero afterward.
The attack and bow motion bits cleared, both discs accepted another attack with the empty bow, and Rynn
walked 892 units in each run before the scripted exit. With the hook disabled, the USA stock bow also recovered
in this fixture. The original imported-bow lockup and the browser and mobile bow workflows still need paired checks.

## Native inventory pointer

Both Windows builds used the same pointer replay in the native inventory. The live selector moved from the bow
in cell 1 to the dagger in cell 0. After clicking the dagger and returning to play, both controllers had the
dagger equipped and the bow unequipped. Clicking the Spells tab displayed its native help box on each disc.
The recipe confirmed the box, closed the inventory with a right click, and exited from gameplay.

The grid, selector, tab draw, outline draw and tint draw matched their native counterparts. Each of the five live
tab nodes used the vtable at `0x51b8b0` on PAL and `0x51ac30` on USA. Both render calls kept their original
argument registers and returned to the paired call sites.
