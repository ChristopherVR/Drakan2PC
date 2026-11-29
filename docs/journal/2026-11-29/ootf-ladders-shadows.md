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
