# Rift Crystal character, blade, and pillar shadows

The D3D11 replay restored copied Order of the Flame quicksaves through F8. Slot 33 changed during the investigation,
so the ledge comparison and the pillar lap use separate snapshots. Every shadow comparison within a location uses
the same save bytes. The pillar lap uses a 60 Hz world target and the playtest invulnerability switch so the
lightning trap allows a full lap.

## Rynn and the blade

On the ledge, the combined run shows Rynn's native floor silhouette and a detached blade-shaped mark on the
wall. With ray shadows off, the native floor silhouette stays and the wall mark disappears. With the native
projector off, Rynn's body silhouette appears on the wall. The engine logs one native-owned caster in the combined
run. The code assigns shadow ownership to the caster's object and generation, so a separately submitted held
item can still cast a ray shadow while the native projector includes it in the floor silhouette.

The three-way comparison shows the detached blade shadow. The screenshots leave the reported count of three
simultaneous blade shadows open. During the pillar lap the native-only run shows a hard-edged character and
weapon silhouette with a long reach across the floor. With both passes on, the ray pass also darkens the floor
under and around that silhouette.

## Central pillar

The pillar room contains a blue lightning emitter on a stone column. The broad floor shadowing around the
column persists with native character projection off and clears with ray shadows off. DXR reports four active
native lights when ray shadows are enabled. The replay identifies the pass responsible for the extra shading.
It leaves open which lights account for the two pillar shadows reported by the player.

The ledge comparison is `build/harness/ootf-rift-shadow-combined-slot33/shadow-pass-comparison.jpg`. The pillar
comparison is `build/harness/ootf-rift-shadow-pillar-baseline/pillar-comparison.jpg`. Its three run directories
contain the input recipe, raw screenshots, and position samples across the lap. The lighting passes can change frame
timing, so the moving frames show corresponding points along the route with slightly different actor positions.

## Fix

The native silhouette strip lookup records the body and the attachments it actually draws. Shadow ownership
still matches each instance's lifetime generation. A weapon that lacks a native silhouette strip remains
eligible for ray casting.

The pillar chamber shares a terrain light list with the torch vestibules. At one captured position, the camera's
ray light list held two torch lights behind the entrance and a third entrance light. Rays from floor sample
points hit the archway model on the way to the two torches. The pillar's own emitter was present in the terrain
light list but lost the camera's three point-light slots.

Within the chamber, the exported ray lighting uses its local emitter and treats the layer's directional light
as fill. The chamber boundary fades contributions from outside point lights and converts the directional term
to fill as the camera moves inside. The native lighting data remains available to the game renderer.

## Verification

D3D11 replays restored the same ledge and pillar snapshots with ray shadows and reflections enabled. On the ledge,
the detached mark disappeared from the wall. The DXR scene dump changed held model `0x31a80` from ray-owned to
native-owned. In the ray-only control, the body and blade were both eligible to cast ray shadows.

During the pillar lap, the scene dump retained the local emitter at `(156672, 210077, 140288)` and a fading
directional term. The three entrance lights were absent. The screenshots show Rynn's native silhouette and the
floor around the pillar with ray shadows still enabled. The installed validation build also contained the
separate DXR indirect-fill change under development. The caster flags and light list verify this change before
that shader runs.

See `build/shadow-fix-before-after.jpg` and the `build/shadow-fix-*.bin.models.csv` scene metadata. The
`scene_models` test covers the chamber interior, the entrance fade, and the exterior.
