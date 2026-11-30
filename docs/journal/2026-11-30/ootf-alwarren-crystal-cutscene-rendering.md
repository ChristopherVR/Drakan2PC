# Alwarren Soul Crystal cutscene rendering

The report shows the shot that begins at 63.17 seconds in the original PC scene “6_4 Tuir's Soul Crystal.”
The converted Alwarren level plays it as Stomp sequence `0x0008000b`. The dialogue in the screenshot starts with
sound 251 in the PC Alwarren bank.

## Reproduction

Start a fresh Alwarren run on a private card. Place Rynn beside the Soul Crystal at (559721, 92866, 395712)
and pick it up with E. Approach Tuiri's return detector at (277620, 49774, 400406) on foot. Capture the
shot from 63 to 68 seconds into the scene. The recipe uses scripted placement to reach the crystal and
detector. The pickup and scene trigger use the normal game logic.

The installed pack reproduces the screenshot in Direct3D 11 at 1280 × 720 with ray shadows and reflections
disabled. At about 62 seconds the cyan shapes cover most of the view. In the next shot they obscure the
skeleton beside Tuiri. The visible gold figure is Tuiri's ghost.

## Effect isolation

Each private pack changes only the named actors' visibility or start messages in the same Stomp sequence.
The crystal still triggers the sequence. The images at `scene_81.png` show the same camera shot.

| Private pack | Observation |
| --- | --- |
| Hide the Glow Morph, object 2456 | Removes the flat blue flare below the skeleton. The solid cyan mass persists. |
| Disable the two Ice Effect emitters, objects 2470 and 2471 | The solid cyan mass persists. |
| Hide the animated balls, objects 2467 and 2469 | Removes the solid cyan mass. The skeleton, ground flare, and Tuiri remain visible. |

## Texture conversion

The animated balls share PC texture 5684, which has all sixteen levels of 4-bit alpha. The installed pack
uses texture 6910. Its alpha selector is 1, which cuts pixels out at a threshold instead of blending.
The base ball mesh bounds match the PC source on every axis.

Six of Tuiri's seven source textures use alpha 170 of 255 throughout. Their installed counterparts
(6857–6860 and 6862–6863) all have selector 0 and draw opaque. The seventh texture is a binary cutout
in both versions. The converter's indexed skinned texture path thresholds alpha at 50 percent. It
was introduced to give overlapping feather and hair polygons depth writes.

The initial replay and the morph comparison are under `build/harness/alwarren-crystal-raster` and
`build/harness/alwarren-crystal-no-morph`. The later comparisons are under `D:/Codex-Alwarren-Soul-Crystal`.
The replay recipe is `build/alwarren-crystal-visual/gameplay.txt`.

## Alpha-preserving trial

The trial re-encodes seven textures from their PC RGBA values. It keeps the existing IDs and indexed
format. A pack comparison found changes only in `RESOURES.TXD`. The stock and trial packs ran against
the same executable (SHA-256 prefix `97b5977a4c98`) with the same settings.

The original alpha values restore Tuiri's translucency and soften the cyan effect around the skeleton.
Both animated balls and the floor flare remain in the scene. The earlier flash still fills much of the
view around 62 seconds. The exact brightness and the character's silhouette remain unverified against
a matched frame from the 1999 executable.

The side-by-side capture is `D:/Codex-Alwarren-Soul-Crystal/alwarren-soul-crystal-comparison.png`.
The alpha changes are in a private test pack.

## Converter fix and installation

`OotfAssetBuilder` preserves graded alpha for the seven affected PC textures by container and source ID.
The indexed format and the existing cutout rules for mesh construction keep the model records byte-identical.
The regression test checks Tuiri's and the glow's indexed textures alongside an unrelated indexed cutout.

A full conversion against the installed pack rebuilt all 23 levels. The archive comparison found seven changed
texture records in `RESOURES.TXD`. The save build `493b53de681b8791` and revision 9 match the previous pack.
The pack installer deployed the verified archive to `dist/DrakanPC/mods/ootf-levels.zip`.

The stock and installed replays use the same executable and the recipe above on separate cards. The two shots
in `D:/Codex-Alwarren-Soul-Crystal/converter-fix/alwarren-transparency-before-after.png` show the ghost and
glow before and after the converter fix. The formats suite passed all 873 tests.

The installed pack restores translucency and blended glow with ray effects enabled as well. That replay still
shows dark streaks near the skeleton that are absent in the replay with ray effects disabled. Both ray settings
were changed together, so the streaks have yet to be attributed to shadows or reflections. The ray-enabled
capture is `D:/Codex-Alwarren-Soul-Crystal/converter-fix/installed-ray/scene_81.png`.
