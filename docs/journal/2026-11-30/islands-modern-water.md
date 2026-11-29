# Modern water in the Islands

The Windows D3D11 player had Modern Water and Ray-traced Shadows enabled, with Ray-traced Reflections disabled. The RTX 5080 completed the DXR water pass after the level's warm-up. The log recorded `water=1 reflections=0 shadows=1`. The coverage debug view showed the pass reaching the open sea. Turning on Ray-traced Reflections in the replay showed the islands reflected in the water.

`scripts/harness/play_run.py` loaded copies of the Order of the Flame slot 33 with F8. The first copy opened over the sea, where approaching enemies triggered full-screen damage flashes. The flashes tinted the sky, water, and HUD in the coverage debug view. The next copy opened over a canyon channel. Three replays of that copy captured 70 screenshots each through a turn and subsequent idle period. They used original water, Modern Water, and Modern Water with reflections. Ray-traced Shadows stayed on.

Across the last 55 screenshots per replay at 1280 × 720, the largest one-sample change that met the open-water test covered three connected pixels with Modern Water, six with original water, and four with reflections. The test considered pixels blue in at least 95% of samples. It looked for a change above 10 RGB levels that returned within seven levels of its previous value in the following sample. Two additional 3840 × 2160 replays captured the turn at the player's fullscreen settings with original water and Modern Water. The screenshot samples did not reproduce a large change confined to the water. Shoreline transitions and individual frames between screenshot requests remain unverified.

Recipes, logs, render stages, and comparison images are under `build/islands-water/`. The runs used copied cards and environment overrides for the graphics settings.

## Low shoreline flights

The harness loaded the mounted slot 33 copy and placed Arokh over the north and east channels. It held his altitude at 52,500 world units and flew him forward with W. The converted terrain puts the sea at 50,304 along both routes. On the north route the placement was near (474112, 52500, 277504), facing north. On the east route it was at (455680, 52500, 582656), facing east.

The renderer wrote 160 consecutive 1280 × 720 frames per route and water mode. The modern runs enabled both Modern Water and Ray-traced Reflections. The original-water runs disabled both. Ray-traced Shadows stayed on. The north coverage replay also captured 160 consecutive frames. Its largest short coverage changes followed Arokh's wings and the moving shoreline silhouette. On the east route the largest flashes tracked enemy beams and impact effects in both water modes.

The fullscreen north replays captured 31 consecutive 3840 × 2160 frames with Modern Water and reflections and 36 with original water. The largest short changes followed wing motion and impact effects in both replays. The reported water-only flicker remains unconfirmed on these routes.

Frames, recipes, and logs are under `build/islands-water/shore-flight/`. `north-shore.mp4` plays the 160 modern-water frames at 30 frames per second for inspection.

## Reflection visibility at the shoreline

At the low north-channel view, the DXR coverage diagnostic showed water opacity near 0.85 across the sea. A CPU replay of mirror rays from the scene dump hit resident terrain in and beyond the view. The reflection toggle changed the rendered pixels, but the bright blue native ripple colour dominated at intermediate viewing angles.

The DXR and WebGPU shaders now use a stronger view-angle blend for scene reflections, with the same endpoints at normal incidence and grazing incidence. Sun glints keep the original Fresnel curve. At world epoch 430 the median maximum-channel change from toggling reflections rose from 19 to 32 display levels among 40,785 comparable water pixels in the sampled right-hand region. The replay used a fixed water clock, and the region excluded pixels whose raster depth or colour differed substantially between runs.

The rebuilt DXR water test passed. A WebGPU Islands replay traced the water scene and exited cleanly. The DXR across-channel comparison shows the rock colours in the reflected water. A repeat of the north flight with the live water clock captured 160 consecutive frames through the channel. The largest short changes followed Arokh's wings. Captures and the comparison code are under `build/islands-water/shore-reflections/`.
