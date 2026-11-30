# Ray-traced torch lighting in Alwarren

Loaded the same private copy of the Alwarren quicksave (slot 33) used for the quick inventory fix.
Ray-traced shadows, reflections and modern water stayed enabled. The player settings used D3D11, borderless
3840 × 2160, DLSS off and auto internal scale. The cave ran on a 4096 × 4096 guide.

The selected cave layer contains 42 point-light records that describe 15 distinct emitters. The three point-light
slots all selected copies of the nearest torch. The renderer now ranks distinct emitters and preserves the fade
when an identical copy replaces the current light record.

Choosing distinct lights still left the deeper room dark. The DXR scene dump showed point-light rays hitting the
sconce mesh 70–150 game units before the emitter. Its origin was within 100 units of the light. The same mesh sat
around each of the three selected torches. DXR and WebGPU now exclude model hits within 0.4 m of a point light
when the model origin is within 0.25 m of that emitter. More distant hits, separate models and directional-light
occluders still cast shadows. The DXR regression uses the same blocker plane with an origin inside and outside
the fixture radius.

The GPU trace identified full-resolution shadow evaluation as the frame cost. DXR now evaluates land shadows
once per 2 × 2 guide block at guide sizes of 2048 × 2048 and up, in the existing half-resolution lighting dispatch.
The full-resolution composite uses depth-weighted samples and traces directly when no nearby depth matches.
Water stays at full resolution. `GSR_RAY_HALF_SHADOWS=0` selects the full-resolution comparison path.

Along the same cave route after the GPU pipeline was ready, the baseline gave 28.7–29.5 fps across three steady
two-second windows. The final build gave 61.3–63.8 fps across seven. The median DXR pass time was 28.8 ms before
and 10.5 ms after. The torch flame, floor and character recovered their lighting while nearby geometry still
cast shadows. The baseline and final runs, recipes and captures are under `build/harness/alwarren-shadow-*`.
