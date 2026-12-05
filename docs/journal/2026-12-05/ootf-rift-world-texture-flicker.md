# Rift World tunnel lighting flicker

The Order of the Flame slot 33 quicksave at 8:21 pm (SHA-256 `FB338FCB08CC`) loaded with Rynn on foot in the Rift World tunnel. Two scripted Direct3D 11 runs used copies of that save, 3840 × 2160 output, DLSS off, and the installed ray settings. Each run captured 25 images at the spawn and 25 after a small turn.

With the installed settings, the tunnel floor flashed brighter on frames that used plain raster lighting while the ray scene was warming. The log places warm pass 170 before `spawn019.png`, then records the ray scene ready and two ordinary ray passes before `spawn020.png`. The run logged 12 warm starts. With `GSR_RAY_WARM_START=0` the second run continued to refresh resident geometry and render ray-traced shadows and reflections. It logged zero warm starts, and the same floor patch showed no comparable flashes in the sampled frames.

Twenty-eight guest memory snapshots from the earlier 8:19 pm Rift World quicksave (SHA-256 `A46AC5B775C4`) showed stable layer storage and four layers changing height at every sample. `ResidentScene::updateHeights` advances the geometry version when vertices move. `RayWater::submit` treats a changed geometry version as a new static world and temporarily presents plain raster output. The geometry version tracks animated positions as well as new scenes, so the warm-start condition can fire repeatedly within one level.

A second 4K pair with regular logging reproduced the flash at both camera angles in the default run and showed no comparable flash in the control. Both repeats completed the input script, captured 50 images, and exited cleanly. Verbose ray logging in the first pair reached the screenshots and clean renderer shutdown, but its output pipes truncated the end of the game logs before the harness could see the scripted quit.

Evidence is under `build/harness/ootf-flicker-rift-4k-default`, `build/harness/ootf-flicker-rift-4k-no-warm`, the corresponding `ootf-flicker-rift-4k-repeat-*` folders, and `build/harness/ootf-flicker-rift-ram`. The comparison sheet is `build/ootf-quicksave-flicker-review/rift-4k-comparison.png`.
