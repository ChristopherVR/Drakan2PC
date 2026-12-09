# Issue #37: the alchemist's shop landing loses its floor and Rynn

Report (D3D11, internal scale 3, borderless 16:9): at the alchemist's shop in Surdana the floor under Rynn turns
transparent, Rynn disappears except for her shadow and cannot move; the camera seems to sink into the wall at the
corner. The reporter attached save slot 12 (`Level 1A - Surdana.rsg`), made while the fault was showing, with
`drakan.log` and `renderer_session.txt`. [Issue #37](https://github.com/ChristopherVR/Drakan2PC/issues/37)

## The save

The save puts Rynn on the upper landing of the shop at the head of the stairs, (476456, 165048, 472651), terrain
layer 277. It loads and plays normally: the view is 277, she walks, jumps and draws the sword
(`build/harness/issue37-load`, Dec 7 build). The stuck state is not stored in the save. While the fault lasts the
player's position at `+0x14` is not updated (see below), so the save recorded where she stood before it started.

The save's mod list names `russian.draft` 0.3.3, which is not available. The game refuses a save whose pack is missing,
so the runs used a copy of the slot with that pack's section removed from `Level 1A - Surdana.rsg.mods`. The
`drakan-character-motion` 1.0.0 pack was installed.

## The shop's terrain layers

From a guest RAM dump after loading the save (`visible` lists, `layer +0x70`):

| layer | what | lists 272 | lists 276 | lists 277 |
| --- | --- | --- | --- | --- |
| 272 | outdoor ground (also below the house) | yes | no | no |
| 273 | lower hall and stairs | yes | yes | yes |
| 275 | terrace round the house | yes | yes | yes |
| 276 | upper workroom | yes | yes | yes |
| 277 | upper landing (the save) | no | yes | yes |
| 278 | roof | yes | yes | yes |

The view layer (`0x4dade4`) follows the camera point with the cell lookup `0x14b6b8`, which only searches the old
view layer's list. The terrain draw and the world update both run from the view layer's list. With the camera point
in the landing's west wall or below the stair ramp, the view steps 277 -> 278 or 273 -> 272: each step is to a listed
layer, but 272 does not list 277. The port's view-layer rule (issue #6) only answered a lookup that found no layer, or
a search over all layers; a lookup that found a valid but unrelated layer was left to the engine. From 272 the lookup
cannot reach 277 again, so the state lasts until the camera point crosses the lower hall's rectangle.

## Reproduction

A private `live_drive.py` mission (not committed) loads the save, places Rynn at the
save position with a set facing, then alternates mouse sweeps (with pitch), walking backwards into the walls and sword
swings, and logs her layer, the view layer and the camera every input sample.

Dec 7 build (copy of `dist/DrakanPC`, D3D11, windowed 960x540):

* `build/harness/live-drive/i37-corner4`, spot 5: Rynn on 277, view 272 for 378 samples. Her position stayed at the
  save point with S and W held, until the camera point crossed the lower hall and the view went 273 -> 277.
  `bad3.png` and `bad5.png` show the report's picture: the landing floor is gone, the grass below the house shows
  through, and only Rynn's shadow (with the sword) remains.
* `build/harness/live-drive/i37-c12-before-2`, spot 3: the same state for 139 samples, `bad1.png`.
* Both started in the 600 view updates after a placement, where the rule stands aside, but they outlasted that window
  by hundreds of samples: the trap itself does not end on its own. `i37-c12-before-1`, `i37-alt-before` and
  `i37-repro-before` did not enter it.

The stuck player is this state. While the view layer does not list her layer the world update does not move her, so
input does nothing. Her collision at the corner was not the cause in these runs: as soon as the view returned to a
layer that lists 277 she moved again.

Two placements dropped Rynn through the landing into the space below the house (layer 272, y 160427:
`i37-corner3` spots 1 and 5). Both were placements a few hundred units off the requested point. Walking never did
this, so it is a harness effect, not the reported collision problem.

## Fix

`drakan_view_layer.h`: while the camera is near the controlled actor, the view must be drawn from a layer whose
`visible` list holds her layer. A lookup result that does not list her layer is now answered like a lookup that found
none: the lookup is repeated from her layer, and if that result does not list her either, the view uses her own layer.
The relation test changed from "either lists the other" to "the view layer lists hers", because only the view layer's
own list decides what is drawn and updated (276 lists 272, but 272 does not list 276). Settle and range rules are
unchanged. The view is the only state this changes. No actor is moved and the camera position is unchanged.

## Verification

Fixed build (`dist/DrakanPC`, full build plus an incremental rebuild with the fix; same harness and spots):

* `i37-corner4-after`, `i37-c12-after-1..3` (D3D11): no sample with a view layer that does not list Rynn's. In
  `i37-c12-after-1` the rule fired twice at the save position: `[view-layer] camera point (475076 165960 471949) from
  layer 278: engine 272, actor layer 277 -> 278`. That is the camera in the landing's west wall, the entry that the
  old rule let through, outside any placement window.
* `i37-c12-after-vulkan` asked for `PS2X_GS=vulkan`, but this Windows build has no WebGPU and fell back to D3D11
  (`renderer 'vulkan' needs WebGPU: using Direct3D 11`). It is a fourth D3D11 run, also clean. WebGPU and Vulkan
  were not tested.
* `build/harness/issue37-load-after` (`loaded.png`, `backed.png`, borderless 3840x2160, D3D11): the save loads on the
  fixed build with the floor and Rynn drawn, view 277, and she walks back, jumps and walks forward.

Tests: `view_layer_policy` covers the shop's layer links (synthetic, no game data): the view walked 272 -> 273 -> 277
with Rynn outdoors, and 277 -> 273 -> 272 with her on the landing, both now held on a layer that lists her. All 193
runtime tests pass.

Not verified: the exact natural camera path of the report, the "she sometimes dies after a jump" part, and the
reporter's Russian pack.
