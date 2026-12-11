# Scene geometry and object motion on PAL and USA

Scene capture reads the selected disc's terrain table, resource managers, class vtables and world view. The
model motion adapter uses six paired native call returns. Each return reached the equivalent routine and
preserved its delay instruction. The model owner comes from the same stack fields on both discs. The camera
position is at `+0x6c` in each world's view and agreed with the nearby Surdana snapshots.

Both Windows builds loaded equivalent native Surdana saves on an RTX 5080 at a 1280×720 window. DLSS Quality
evaluated a 640×480 render into the 960×720 viewport on each build. Both detected animated model parts and
replayed stable object motion. Each exported 483 terrain layers and 171 water layers. PAL produced 168,889
terrain triangles and USA produced 168,865.

A separate replay enabled Modern Water, ray shadows, global illumination and reflections. Both builds
evaluated the DXR scene with resident models, native lights and active model BLAS refits. The final samples
contained 1,266 model instances and 27,756 native water triangles on each disc. Screenshots showed the water
and shadow changes in the same Surdana view. All four replays exited through the input script.

The geometry and model tests passed, including capture from the relocated terrain table. The optional DLSS 5
bridge is absent from these source builds. Paired ray coverage on other scenes and supported backends remains open.
