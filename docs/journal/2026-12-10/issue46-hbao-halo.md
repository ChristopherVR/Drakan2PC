# Issue #46: HBAO halo behind Rynn

Direct3D 11, internal scale 3 (1536 x 1536 world pass), `ambient_occlusion = hbao`, `material_detail = all`.
Commits 3cebe9b1 and a5001417 (slope fits at silhouettes) removed the wall-corner smudge but not the halo: on save
slot 12 (a copy), with ray shadows off for a clean A/B, HBAO still laid a cloudy, silhouette-shaped dark patch on the
door jamb behind Rynn's head and shoulders. With AO off the jamb was clean.

## Measuring the AO buffer

The AO pass draws straight into the world target (blend ONE / INV_SRC_ALPHA), full resolution, with no blur,
upsample or temporal step of its own, so the halo had to come from the shader itself. A temporary hook (removed
again) wrote the world depth buffer and the AO constants every 30th AO pass. A NumPy copy of the shader run on the
dump of the `loaded` frame matched the real AO (one minus HBAO over AO-off) to within 0.01 at the points checked
(0.171 vs 0.176, 0.45 vs 0.455, 0.079 vs 0.082, ...).

The constants for that frame: focal 576 x 1097 render pixels (the square world target is stretched to 16:9),
`maxRadius` 216 px (72 GS px x 3). Rynn is at view depth 1030 to 1100, the jamb behind her at 1570 to 1730.

Per-sample output for a halo pixel on the jamb (z 1711):

- the kernel's screen radius is capped at 216 px, which at that depth covers a world radius of
  216 x 1711 / 576 = 642 units;
- samples landing on Rynn are 650 to 700 units away and 640 units "above" the wall plane, so the horizon
  sine is 0.9 to 0.96;
- their weight was `1 - dist / 900`, 0.22 to 0.27, because the falloff used the fixed 900-unit reach, not the radius
  the kernel samples at that pixel.

HBAO takes the largest sample per direction, so three such directions gave the jamb 0.27 to 0.36 of darkening in
her shape. The slope fits were valid at these pixels (both sides fitted on both axes), so the earlier silhouette
guards had nothing to reject: the wall pixel itself is fine, only the far-away sample is wrong.

Excluding samples on Rynn from the copy (for background pixels only) measured her halo directly: 66,283 background
pixels darker by more than 0.03, 20,249 by more than 0.1, up to the 0.45 cap.

## Fix

Both shaders (HLSL and WGSL in `runtime/gs/src/ambient_occlusion.h`) now fall off over the world radius the kernel
covers at the pixel: `falloff = max(radius.x / focal.x, radius.y / focal.y) * z`, `weight = 1 - dist / falloff`.
Where the screen radius is not capped (near surfaces) this equals the 900-unit reach, so the weights there are
unchanged. With the change the same measurement gives 6,926 pixels above 0.03, 2,181 above 0.1, maximum 0.18
(samples on her that are still inside the kernel radius of the surface behind). A quadratic falloff
(`1 - dist^2 / R^2`) was also tried; it left more halo (max 0.34) and pushed the depth-step contact in the existing
synthetic test to the 0.45 cap, so the linear form was kept.

Rynn's armour still has some dark speckle with HBAO. The diagnostic shows real 15 to 20 unit steps between
overlapping armour pieces, caught by the innermost tap 13 px away; it is unblurred per-pixel AO of real geometry,
not a halo, and is unchanged by this fix.

## Test

`ambientOcclusionHaloTest` in `runtime/gs/tests/test_synthetic.cpp`: a far wall at depth 2400 with a figure-sized
panel at depth 1800 in front of it, scale 3, SSAO and HBAO. Before the fix the wall beside the panel read RGB 128 to
162 instead of 180; after it all four checked wall pixels are 180. The depth-step, grazing-floor and wall-floor
contact tests still pass. The WebGPU synthetic variant is not configured on this PC, so the WGSL copy was changed
in step but not run.

## In-game check

Rebuilt with `Build-LocalGame.ps1 -Incremental` and replayed with `play_run.py` (`DRAKAN_GAME=d2`), runs under
`build/harness/issue46-fix-*`:

- Slot 12, ray shadows off, same pose as the earlier runs: the cloudy silhouette on the jamb behind her head and
  shoulders is gone; the jamb now matches the AO-off frame. The frame's own recess and the wall and floor corners
  keep their occlusion (`issue46-fix-c12-ns-hbao` vs `issue46-c12-noshadow-hbao` and `issue46-fix-c12-ns-off`).
- Slot 12 with the reporter's settings (shadows on): no smudge around the door frame. The cloudy dark patches that
  remain on the door surround are in the AO-off frame too, so they are the texture, not occlusion.
- Slot 33 (open terrain), shadows off and on: the darkening on the stone block behind her legs is gone; the
  cliff-to-grass contact still darkens in the camera sweep (`issue46-fix-c33-sweep-hbao`).
- Slot 12 sweep (`issue46-fix-c12-sweep-hbao`): corners and frame recesses keep their AO, no halos.
- Issue #47 check: slot 13 with the same sweep and `modern_water = 1` shows no pale square on the bank in `p4`,
  `r1`, `l1` to `l3` (`issue46-fix-c13-water-sweep`).
