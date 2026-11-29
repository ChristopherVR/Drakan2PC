# Grotto ladder and character shadow

The installed Order of the Flame pack preserves the positions, rotations, and visible vertices of all 14
original Ladder objects across five levels. Grotto object 371 stays at `(224251, 33520, 157403)` with a
270-degree Y rotation in the level file. Grotto and Wartok Canyons share installed class 4092. Their
original models have identical vertex positions despite separate model IDs.

Four source ladder classes have thinner collision boxes in the installed pack. The House Ladder in Alwarren,
the Shaft Ladder in Islands, and TallLadder in Grimstone Mines go from 0.05 to 0.02 level units deep.
The Prison Ladder goes from 0.03 to 0.02. Grotto, Wartok Canyons, and Grimstone's ShaftLadder keep their
source box dimensions. The effect of the thinner boxes on mounting or grip still needs a live comparison
at those placements.

## Climbing at the original placement

The D3D11 replay used a copy of Grotto slot 33, the installed pack, and a capped 60 Hz world. The script put
away Rynn's sword, placed her south of the ladder, and held W. It moved only Rynn. She centered on the ladder
at X 224251 and Z 157174 and rose from Y 34581 to 37557 during the climb. At Y 38471 she moved forward off
the ladder and then walked across the upper passage at Y 38349. A shorter run also paused on the ladder and
descended with S.

The installed packs leave the six native `SYSTEM.ADB` ladder clips, 1877 through 1882, in place. The original
PC game's ladder clips use 33 nodes and 20 channels. The native PS2 clips use 65 tracks and 32 channels.
The replay verifies the climb and dismount. Frame-by-frame hand and foot contact against the original PC
animation remains unverified.

## Shadow at the grab

With ray-traced shadows off, the screenshot at the grab shows a long, hard-edged silhouette across the floor.
The same climb with `DRAKAN_NATIVE_CHARACTER_SHADOWS=0` removes that silhouette. Both runs climbed with
their X and Z fixed at the same position. The diagnostic disables the native character projector at PAL
`0x1ab890`, so the silhouette comes from that pass. Comparison against the original PC projection remains
open.

The private captures, input recipes, logs, and model comparisons are under `build/ladder-review/`.
Compare `grotto-center-native/reach.png` with `grotto-center-no-native/reach.png`. The full ascent and
dismount are in `grotto-top/`.

## Rung contact and shadow correction

The original Grotto shaft ladder has 31 rungs at roughly 156 world units apart. The original PC climb clips
advance about 158 units per step and alternate one hand and the opposite foot. The PS2 clips advance about
199 to 206 units per step. The native controller then places Rynn at 211.59-unit intervals. That accumulated
error explains why the port's hands and feet crossed the original rungs even though their horizontal
positions were near the ladder.

The Grotto ladder controller now indexes steps at 156 units. The root-motion hook scales movement within
each clip to match. The pose correction brings the planted fingertips and toes to the corresponding rung,
preserves upper and lower limb lengths, and releases a moving limb until it reaches the next rung. Rynn
keeps the native rig and the native mount and dismount transitions.

The original native shadow's horizontal-to-vertical projection ratio grew from 1.07 on the grab to
1.39 at ladder idle. The projector caps that ratio at 0.65 during the Grotto climb and keeps the light's
horizontal direction. It still draws Rynn's silhouette. The cap affects the native projector for this climb
with the same lighting data available to the rest of the scene.

The replay started from the same copied Grotto save. The patched pose reached its target rungs during ascent,
idle, and descent. At step 4 the four planted contact joints were within 0.1 unit of their targets. Before the
fix they were 40 to 78 units from the nearest rung. Reconstructing the posed mesh showed hand and
boot vertices within 17 units of the intended rung centers in the patched idle capture. Rynn climbed off the
top and moved into the upper passage at 60 Hz and at the uncapped world rate. The copied save remained byte
identical.

The PC comparison uses the retail animation tracks and ladder mesh. The live replays use the PAL port.
The pose dumps and screenshots are under `build/ladder-review/grotto-pose-before/`,
`build/ladder-review/grotto-pose-fixed/`, and `build/ladder-review/grotto-final/`. The final run measured a
shadow projection ratio of 0.65 during the grab, ascent, idle, and descent.
