# Grimstone Mines tunnels: see-through walls (reproduced, cause narrowed)

Owner report (OotF 04 - Grimstone Mines, quicksave Slot 33 of 2026-11-29 06:24): "a lot of these tunnels have
clipping textures where you can see through". The 2026-11-28 report in the same level was not reproduced
([grimstone-see-through.md](../2026-11-28/grimstone-see-through.md)); this time it was. Nothing is changed yet.
Runs, recipes, the private card copy and the evidence pictures: `build/review/tunnels/` (`runs/`, `recipes/`,
`card_q/`, `evidence/`), not committed.

## 1. Setup

The quicksave was copied into a private card (`card_q`, with the Settings folder of the earlier review) and loaded with
`play_run.py --save-ootf build/review/tunnels/card_q --env DRAKAN_GAME=d1` (the `dist` exe and its `drakan.ini`, so
HD textures and the owner's video settings). Rynn starts in the pillared brick hall (Rynn about 275170, 56976, 206333)
with the blue-arched corridor behind her.

## 2. What the runs show

| Run | Input | Seen |
| --- | --- | --- |
| `t-look` | turn 8 x 45 degrees, then pitched up and turned again | no hole; the ceiling stones have bright yellow lines along their seams |
| `t-look-nohd` | the same with `DRAKAN_HD_TEXTURES=0` | the same yellow lines: they are torch light on the mortar of the original texture, and the stones are cut along triangle edges by the original mapping. Not see-through |
| `t-walkf` | W held for 10 s | from f12 on Rynn stands pressed into the mouth of a narrow corridor and the camera is against the wall: a jagged strip through the dark wall shows a lit yellow wall, a pale stone surface and a sliver of the lilac clear colour (`evidence/hole_corridor_mouth_zoom.png`). **The reported fault.** |
| `t-walkfd1`, `t-walkfd2` | the same with RAM dumps | Rynn's path differs between runs (she does not reach the same mouth); not reproduced. `t-walkfd2` f18: the camera inside Rynn's head |
| `t-back`, `t-back-native` | S held (walk backwards through the blue-arched corridor), the second with `camera_follow 0` | the camera runs along and into the corridor's wall tiles; large slabs and dark wall backs fill the view (`evidence/backward_walk_sheet.png`). Same with the PC follow off, so the native camera does it too |
| `t-back-trace` | the same with `DRAKAN_CAMERA_TRACE=1` | the camera trails its native target by about 200 units (towards Rynn while she walks back), so the rubber-band lag is not what puts it in the wall |

## 3. Geometry and camera code

* The corridor walls near the camera are registry objects of type 8 ("static level pieces"), classes `0x10011`,
  `0x10013` and `0x10014` (dump `t-back/ram_s13.ram`, script logic as `live_drive.py`'s registry walk). In the
  converted OotF levels the tunnel walls are these tile models, not terrain.
* The follow tick `0x41f848` tests its target twice:
  * `0x21ad48` casts four rays from the pivot to the corners of a 64 x 48 near rectangle through `0x376170`, which
    gathers only terrain-layer entries of the target's layer (`0x374ed0` adds records with `+0x20 = 0` only, flags 2).
    Terrain only.
  * `0x21b280` sets an object filter on `ctx+0x348+0x578` (all classes, then off: class `0x10052` and types 10, 16, 11,
    9; in one branch also `0x100b9` and types 3, 7, 6, 17) and sweeps with `0x375a80`. Type 8 is not filtered out, so
    the wall tiles should count. The glue comment on the hook says it "finds the walls of an interior".
* So the native camera does test the walls, yet the camera ends inside them in the converted tunnels. Not settled yet:
  whether the sweep's sphere / segment misses the converted tile models (collision data of the converted models,
  their bounds in the sweep's broad phase, or the layer `0x375a80` searches), or whether the target is right and the
  camera body still crosses the walls on its way there.

## 4. Next steps

1. Make the fault repeatable with `place` at the corridor mouth of `t-walkf` f15 (no dump of that run; the f12 to f19
   frames give the place), then log the `0x21b280` input and output target per tick with the camera trace.
2. If the sweep misses the walls, compare a converted `0x10011` tile's collision data with a Drakan 2 interior wall
   tile (Surdana cellar) and fix the converter; if the target is right but the camera body crosses, keep the eased
   camera on the near side of the swept target (a port-side clamp on the follow tick).
3. The near-plane loss of the VU1 clipper (no -z clipping, `graphics.md` section 0) still applies once the camera is
   that close to a wall; it is a secondary effect, not the cause.

## 5. Follow-up: the holes are seams, not the camera (same day)

* `DRAKAN_CAMERA_TRACE=1` now also logs the object sweep of each follow tick (`[cam-sweep]`: origin, target in and
  out, result). On the backward walk it hit on 21 of 301 ticks (one wall); it does see the converted tiles.
* A port-side sweep from the four near-rectangle corners (the object version of `0x21ad48`) was built and tried. It
  pulled the camera in 17 times on the forward walk, but the clear-colour count of the frames did not change (doorway
  frame 144,055 pixels before and after, the save's first view about 2,200). It was taken out again; the patch is
  `build/review/tunnels/corner-sweep.patch`.
* Clear-colour pixels (81, 83, 111) are an objective hole measure. They appear from ordinary camera positions in the
  open hall: thin slits where the dark doorway walls (`Corner`, PC model 3691 `corner(temp)`) meet the ceiling
  (`Ceiling`, 3690 `ceiling(temp)`) beside `Archway 01` (3689) at x 274432 to 278528, z 208896 to 212992.
* Not the converter's placement: every PC object in that box is in the converted level with the same position,
  rotation, scale and flags (`scratch/objdiff.ts`), and the terrain is identical.
* Not dropped faces: PC `Archway01` and the converted RESOURES 6779 are both 42 triangles in a unit box; the ceiling
  tile is 2 triangles on both sides.
* Open: whether the PC tiles leave the same gaps (they are placeholder pieces) or the PS2 placement / drawing opens
  them. A hand-placed render of the PC tiles (`cmp_pcmodels.png`) did not line up with the game frame and decides
  nothing. Next: rebuild the scene from each tile's matrix in the RAM dump with the converted meshes
  (`dump-pack-model.ts`, a folder-reading copy of `dump-ps2-model.ts`) and render it from the dumped camera; then the
  same transforms with the PC meshes.

## 6. Cause: the Drakan 2 dungeon kit drawn in place of the OotF tiles (same day)

* The placement of each tile was read from the RAM dump of the save's first view (`t-look/ram_a0.ram`, registry
  entry +0x14 position, +0x20 3x3 matrix; camera = ctx+0x4b4 -> +0xfc -> +0x10 -> +0x148). A level yaw `r` is the
  engine matrix of `90 - r` degrees, applied as `M * v`; the tile spans `x` from `pos - 2048` to `pos` at yaw 0. Rendered
  from the dumped camera at a 104 degree horizontal field of view the scene lines up with the game frame.
* With the OotF meshes (`Mountain World Common` 3684 Right Turn, 3689 Archway01, 3690 ceiling(temp), 3691 corner(temp),
  3685 RightOpen) the hall is closed: every pixel where the game shows the clear colour is covered, mostly by the
  archway's outer side faces and its top strip.
* The models the game draws are not those meshes. `WORLD_PROP_SUBSTITUTIONS` (`ootfps2worldprops.ts`) replaces the whole
  OotF dungeon kit with the Drakan 2 WORLDCON "(H) PS2" remakes (`useDiscModel`): the OotF polygons stay for collision,
  the drawing is the remake's strip display list (Archway01 1463 triangles from 904 vertices, ceiling 252, corner 480,
  Right Turn 743). The polygon comparison of section 5 looked at the collision mesh only.
* Rendered with the remakes' display-list triangles, the same view shows both slits beside the arch where the game shows
  them (`build/review/tunnels/remake/zoomd.png`: game above, remake render below). The remake edges are rough and do not
  close against each other or against void in the OotF layouts (here the archway's sides open onto empty space; Drakan 2
  always flanked its arches with wall pieces). The original PC game has no gaps here.
* Holes in this view at 1920 x 1080 (pixels the OotF tiles cover and the drawn set leaves open): all remakes 2,223; the
  archway drawn as OotF and the rest as remakes 572; everything OotF 0. Mixing pieces opens new gaps.
* A backing shell of the OotF faces behind the remake does not work: the remake surfaces lie up to more than 256 units
  behind the OotF planes and outside the OotF tile boxes, so the shell shows through the stones (5,000 to 100,000 pixels
  in this view) and still leaves holes at corners. Faces on the tile box planes only: the same.
* Scripts and renders: `build/review/tunnels/remake/` (`reg.py`, `cam.py`, `soup2.py`, `rend3.py`, `shell*.py`).

The owner chose to keep the Drakan 2 kit and fill its gaps in the converter (section 7).

## 7. Fix: seal patches for the Drakan 2 kit (same day)

* `ootfseal.ts` `sealPatches`, used by `useDiscModel` for rows with `seal` (the dungeon kit rows of
  `ootfps2worldprops.ts`: hallway kit, stairs, entrances). Every OotF polygon on a plane of the OotF tile's box is cut
  into cells of 1/64 unit (32 world units). A cell is open when no remade triangle at or behind the face (within 0.3
  units; stone in front of the face does not count, a glancing view passes behind it) covers its middle. Open cells,
  grown by one cell, become patches 0.004 units (8 world units) behind the face, merged into rectangles and clipped to
  the OotF polygon, with the texture of the nearest remade triangle and its UV mapping carried on. Ceiling and floor
  faces also get the whole face as a backstop just past their deepest stone (the vaults reach about 52 units above the
  OotF ceiling), which closes the pin holes between the remade triangles. Walls get no backstop: their far side can be a
  neighbouring room.
* The front of an OotF face comes from its winding (the PC winding, front = reverse of the right-hand normal); the
  converted vertex normals do not always agree.
* Cost: Archway01 1463 -> 1731 drawn triangles, Right Turn 743 -> about 1370, ceiling 252 -> 488. Frame rate in the
  test views unchanged within run noise.
* Checked first offline (the scene from the RAM dump with the drawn triangles of the converted models,
  `build/review/tunnels/sealtry.mts`): every pixel where the game showed the clear colour in the first view is covered,
  patches sit in front of remade stone on 406 of 2 million pixels by a few units.
* In the game (quicksave, private play folder `build/ootf-run/play-tunnels` with the converted pack): pixels of the exact
  clear colour (81, 83, 111) over the 17 look-around frames 27,137 -> 144, over the 16 backward-walk frames 9,009 -> 6.
  The near-colour count (+-3) stays at a few hundred per frame: those are stone texels of that tint, not holes.
  Evidence: `build/review/tunnels/evidence/seal_a0_before_after.png`, `seal_up1_before_after.png`; runs `seal2-look`,
  `seal2-back`.
* Left: a few pin holes in remade walls (88 pixels in the steepest upward frame). Players get the fix with the next pack
  conversion.
