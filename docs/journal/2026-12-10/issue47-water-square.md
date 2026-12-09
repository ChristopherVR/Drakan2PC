# Issue #47: pale square on the Surdana river bank

Level 1A, modern water on (D3D11, DXR pass). A pale, foam-textured quad lay over the grass bank beside the river,
flickered with the view and vanished from far away. Commit 82bf81b7 (alpha cutouts in coverage) did not change it:
the square reproduced on a build that contains it.

## Reproduction

Save slot 13 (a copy), the reporter's settings (`modern_water = 1`, `ambient_occlusion = hbao`,
`material_detail = all`, scale 3), `DRAKAN_GAME=d2`, and a `play_run.py` recipe that loads through Continue,
pitches the camera down in `mouse 0 6 10` steps and yaws left and right. The square was in `p4`, `r1` and `l1` to
`l3` of `build/harness/issue47-sweep-after/`.

## What drew it

- `GSR_MODERN_WATER=0`: no square; the raster water ends at the bank (`build/harness/issue47-mwoff/r1.png`).
- `GSR_WATER_COVERAGE_DEBUG=1` (red: native water hit, green: coverage, blue: passed the native depth test): the
  square was white, so the ray pass shaded it as water (`build/harness/issue47-dbg1/r1.png`).
- A temporary log of every reconstructed water triangle (draw state and world positions, one frame in 60) showed
  that every water triangle came from the native water scope with one state (`ATST GREATER 2`, `ZTST GEQUAL`, no Z
  write). Only two other triangles matched resident water, a small quad well away from the square. Near Rynn the
  river grid is 512-unit tiles at y about 159800 whose vertices move by up to 75 units with the waves.

So the square was the river grid itself, in two parts:

1. **Coverage ignored the GS depth test.** In the CPU-clipped water path (`Effects.w & 2`), the native grid gives the
   water distance and the reconstructed water-scope triangles only prove coverage. `coverageOpacity` accepted any
   reconstructed hit along the whole ray. Where a tile runs under the low bank, the GS rejects it (the bank is in
   front in the GS depth test) and draws grass. The ray found the hidden layer behind the bank, called the pixel
   covered, and the native grid, lifted by a wave to just above the bank, passed the native depth test. The tile was
   shaded as water over dry grass. With the fix, the same debug view turns the square red (native hit, not covered)
   and leaves the real river white (`build/harness/issue47-fix-dbg1/r1.png`).
2. **Foam sheets on flat banks.** Inside the GS water region, a tile whose native surface sits a few units above a
   nearly flat bank has a tiny vertical depth over its whole area. The foam band (`kFoamDepth`, 30 units vertical)
   then covered the tile with foam. That pale, tile-shaped strip stayed after part 1 was fixed
   (`build/harness/issue47-fix/r1.png`). It appears only when waves lift the tile, so it flickered.

## Fix

- `ray_water.hlsl` `coverageOpacity` and `ray_trace.wgsl` `accept(kCoverage)`: a reconstructed water layer counts
  only where its own depth is not behind the raster depth, with the tolerance of the existing native depth test. Its
  reconstructed position carries the draw's own GS depth, so this repeats the GS depth test that decided where water
  was drawn.
- `shoreBand` (both shaders): the vertical foam band is multiplied by a horizontal reach limit. The bed normal comes
  from the raster depth of the pixel and its right and lower neighbours. The horizontal distance to the waterline is
  `depth / tan(slope)`, and foam fades out between 0.25 m and 0.5 m (`kFoamWidth`). Sloped shores keep their foam line.
- `GSR_WATER_COVERAGE_DEBUG=7` writes the band before (red) and after (green) the limit.

## Tests

- `ray_water` (DXR): a water layer hidden under a bank at y = -50 (native water at y = -20 above it) must leave the
  bank pixel unchanged, and a layer drawn over the bank must still shade. This fails without the coverage change.
- `ray_water_foam_band` (DXR, mode 7): a sloped bed keeps its band (0.96 / 0.96); a flat bank 5 units under the
  surface keeps the vertical band (0.93) but gets no foam after the limit (0). This fails without the limit.
- `ray_trace_water_coverage` (WebGPU): the same two cases. No WebGPU build tree exists on this machine, so the WGSL
  change and its test were not compiled or run here.

## Verification

Rebuilt with `Build-LocalGame.ps1 -Incremental`; all 194 runtime tests pass (6 data-dependent skips). Runs with the
reporter's settings:

- `build/harness/issue47-final-sweep/` (original recipe): no square in any shot.
- `build/harness/issue47-final-dense/` (57 shots: pitch, 6 left and 12 right yaw steps with paired frames, five
  walk steps to and into the river): no square; water still reaches the banks.
- `build/harness/issue47-final-dense-aooff/` (same with `ambient_occlusion = off`): same.

A thin foam line along the waterline remains, as intended. The banks still show the plain raster water band where
the native grid lies below the bank. That band was there before and is not part of this issue.
