# Rift Crystal Slot 1 wall gaps and ceiling patches

Order of the Flame Slot 1 loads into Rift Crystal with Rynn at `(150775, 212763, 156608)`. From the save, a quarter turn right faces a torch-lit side corridor with narrow breaks along both entrance corners. A half turn from the saved view faces the barred-door corridor. Looking up there shows irregular pale patches between dark ceiling blocks.

## Wall gaps

The upper right corner of the side corridor has a blue-grey opening with no depth written at the sampled pixel. The adjacent masonry writes depth. This confirms a visible coverage gap at the wall-to-ceiling joint. Narrow strips further down the corner show recessed surfaces. Collision was outside this review.

## Ceiling patches

The pale patches appear in the raster color before ray effects. Samples across the pale areas fall on the same flat plane at world Y 213856. Nearby dark block faces write depth 2 to 24 world units below it. The pale surface shows between the nearer blocks.

## Replay

The installed Direct3D 11 build reproduced both artifacts on a copied card. The sweeps used fixed 5× internal scale and a 16:9 aspect ratio. The first used the player's ray and texture settings. The second disabled ray shadows and reflections. The third also disabled HD texture replacement and upscaling. Both artifacts remained visible in all three sweeps. The pre-composite color and depth capture used the CPU vertex path and 3× internal scale. The player's Slot 1 and graphics settings matched their initial SHA-256 hashes after the review.

The sweep frames are under `build/harness/ootf-slot1-fixture-full`, `build/harness/ootf-slot1-fixture-noray`, and `build/harness/ootf-slot1-sweep-native-textures`. The replay inputs and raw geometry, raster, and depth evidence are under `build/ootf-slot1-wall-review`.

## Fix

The wall patch and ceiling backing were recessed away from each other. The converter now joins the backing to the wall patch along shared edges of the original dungeon tile. The added strip uses the stone texture from the remade mesh. The wall and ceiling collision records are identical to the original pack.

The pale ceiling patches came from two textured cells of terrain layer 836 at Y 213856. Each cell intersects the relief of a Straight01 replacement roof. With the replacement roof present, the converter retains the cell's collision and suppresses its draw. Neighbouring terrain cells keep their authored textures and flags.

The local installation applied the rebuilt model archive, Rift Crystal level, and its terrain texture archive to the existing pack. The pack kept build `493b53de681b8791` and save revision 9. In the staged replay the visible opening closed and the patchy ceiling showed continuous dark stone. The 3× pre-composite wall capture went from 174 uncovered pixels to one isolated pixel in the same corner crop. All 878 format tests and the TypeScript check passed.

After installation, Continue selected Slot 1 and I repeated the same turns and upward look. Both views matched the staged result. Depth at the pale ceiling locations moved from the terrain plane to the replacement roof. The original save and graphics settings matched their previous hashes. The installed run is under `build/harness/ootf-slot1-fixed-installed`. The before-and-after images are under `build/ootf-slot1-wall-review`.

## Pinhole and walkthrough

The remaining upper-wall pixel fell on the edge of a small Straight01 patch. The ceiling backing now turns down behind the wall patch by one seal cell. The overlap covers that edge, and a small depth bias separates the two drawn surfaces.

Walking from Slot 1 also exposed floor-level slivers at the entrance to the torch corridor and a small opening along the inner edge of the barred-door arch. The converter now extends the wall seal across the floor contact of roofed tiles and joins the arch's inner wall at its original edge. The added geometry uses the remade stone material.

The installed pack updates the drawing records of 20 dungeon models. The archive comparison verified the original collision vertices, collision polygons, and save manifest. Continue selected Slot 1 for both 5× walkthroughs. Rynn walked from the saved junction to the end of the torch passage and up to the barred door on the other route. Captures look forward, up each side, and back down the passages.

At the original wall corner, the 3× depth and clear-color check went from one uncovered pixel to zero. Two and three pixels remained at the left and right wall feet, down from 32 and 105. The 5× oblique view of the barred-door arch still shows a small slit, with 57 uncovered pixels in the diagnostic crop down from 125. The pale ceiling patches stayed gone. The Slot 1 save and graphics settings matched their initial hashes. All 878 format tests and the TypeScript check passed. The two walkthrough contact sheets are under `build/ootf-slot1-wall-review`.

## Closing the remaining slit and wall-base gaps

The arch slit lay between the ends of two recessed ceiling returns. Their end profiles now share a stone corner face. The wall-base strips overlap the adjacent tile at their ends. The installed update rebuilt only the drawing records of the two affected Straight01 and two Archway01 models. The collision vertices, polygon records and save manifest matched the preceding pack.

Continue loaded Slot 1 for both checks. The 3× wall check reproduced the entrance view and the 5× replay walked down the barred-door corridor and looked up from the same oblique angle. The two wall-base crops went from two and three uncovered pixels to zero. The arch crop went from 57 to zero. The original save and graphics settings retained their hashes. The comparison is `build/ootf-slot1-wall-review/last-corners-before-after.png`.

## Moving recheck

Two more walkthroughs used Continue on a copy of Slot 1. Rynn reached the end wall of the torch corridor and the barred door, then turned and walked back while the camera looked along the passage and up toward both walls. The installed pack was the corner-closure build from the preceding check.

The barred-door walkthrough showed no wall or ceiling openings in the captured views. In the torch corridor, two narrow vertical seams showed the background when approaching the junction on the return trip. A second pass sampled 18 pre-composite depth frames. Six return frames showed pixels at those seams with the clear color and no rendered depth. The largest connected opening covered 13 pixels at 3× internal scale. The checked ceiling surfaces and the earlier wall-base gaps stayed closed in the captured moving views. The full walkthroughs, depth captures, and marked return view are under `build/ootf-slot1-wall-review`.

## Torch corridor vertical slits

The return views traced both openings to the solid Straight01 walls. The converter now adds continuous stone backing behind those walls. The first backing stopped at the authored ceiling edge and left four depthless pixels high on the right when viewed upward. The final backing extends behind the ceiling lining. The installed pack changes only the drawing records of the two Straight01 models and retains the collision data and save manifest.

Both final runs loaded Rift Crystal through Continue on Slot 1. The 3× replay produced 20 color and depth samples around the return walk with zero clear-colored pixels lacking depth. The 5× replay reached the junction, from world X 159243 at the far end back to X 150888. Both seams stayed closed in the 12 moving return captures and the junction view. The capture sheet is under `build/ootf-slot1-wall-review/ootf-slot1-torch-junction-5x.jpg`. All 879 format tests and the TypeScript check passed.
