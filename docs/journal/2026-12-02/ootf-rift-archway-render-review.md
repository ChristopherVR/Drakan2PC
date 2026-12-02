# Rift Crystal archway lighting and floor outlines

The live Order of the Flame session showed blue-black shading on the arch and thin bright outlines along the floor under it. The latest Slot 33 copy, saved at 16:50, restores Rynn at the entrance to the crystal-pillar chamber. Its SHA-256 starts with `EE359F427225`. The review ran the installed Direct3D 11 build with a copied card.

## Lighting

The same doorway view shows a much darker chamber and floor when ray-traced shadows are enabled. The direct-light-only diagnostic reproduces the darkening. The ambient-occlusion-only diagnostic leaves the floor and blocks close to the native view. With ray-traced shadows off, the chamber stone still has a blue tint, but the floor and wall blocks are visible.

All four runs used a fixed 5× internal render scale and kept reflections, modern water, and native character shadows enabled. Global illumination was off. Each run loaded Slot 33 and exited cleanly. The diagnostics logged their applied masks. A fifth run at 8× reproduced the darkening, so the effect occurs at both tested internal scales.

## Floor outlines

The dark strips and bright fringes at the base of both arch columns follow the direct shadow boundary. They appear with the full ray-traced shadow pass and with direct shadows alone. The strips and fringes disappear with ray-traced shadows off and with ambient occlusion alone. The floor tiles and column geometry remain visible across the comparison.

The direct shadow pass applies a per-channel visibility ratio to the base image in `landShadow` and `shadowRatio`. The comparison isolates the effect to that pass. The exact light and occluder responsible for the boundary remain unverified.

## Evidence

The replay recipe is `build/rift-archway-review/pillar-recipe.txt`. The four primary runs are `pillar-combined`, `pillar-native`, `pillar-direct`, and `pillar-ao`. Compare `door.png` from each run for the stationary view. The `pillar-scale8` run checks the same view at 8×. `archway-comparison.jpg` and `threshold-detail.jpg` collect the matching views in the same review folder.

The installed executable, player quicksave, and `drakan.ini` had matching hashes before and after the primary comparison runs.

## Native lighting in deep ray shadows

At the saved doorway, the ray pass selected two torches, a nearer point light, and the layer's directional light. A scene and depth capture placed a shaded floor sample about 5.8 m from the camera. Rays from that sample toward both torches and the directional light hit the surrounding masonry. The native raster still supplied warm floor color. The ray pass's visibility ratio reduced that color to near black.

The opaque shadow pass now uses the native raster as an approximation of indirect fill when direct light is heavily blocked. The fill rises smoothly with the fraction of direct light removed. Its maximum is 35% of the native display color. The formula leaves fully lit pixels and ambient-occlusion-only pixels unchanged. Water and reflected rays use the original ratio, and the diffuse global illumination path supplies its own indirect light.

The matching Direct3D 11 captures had ray-traced shadows on and global illumination off. In a patch just inside the entrance, the median display luma rose from 14.5 to 40.6 on a 0–255 scale. The native color at that patch measured 81.2 in both captures. The archway floor outlines were less prominent and remained visible at the column bases. A walk around the central pillar showed the lightning bolts and cast shadows in the rebuilt game.

The `scene_models`, `ray_water`, and `ray_water_lost_signal` tests passed. Naga parsed and validated the WebGPU ray shader. The game replay used Direct3D 11. The installed game kept ray-traced shadows enabled, and the player quicksave and settings hashes matched their values before the update.

The matching frames are in `build/rift-archway-review/ray-shadows-before-after.jpg`. The pillar walk is in `build/rift-archway-review/fixed-pillar-route.jpg`. The raw captures are in `baseline-dump` and `fixed-warm-dump` under the same review folder.
