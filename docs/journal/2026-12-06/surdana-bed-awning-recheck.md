# Surdana bed and alchemist recheck

The runs used copies of the local saves and the deployed PAL executable built from `aa32a1fe`. Vulkan selected the RTX 5080. The game loaded the installed character-motion 1.0.0 and OotF packs. The reporter's Russian pack and `a0e347d` build were unavailable.

## #34 Bed Fancy

At 30 FPS, standing jumps beside the mattress rose 676 units with the club drawn and about 679 units with it sheathed. Jumping forward from the exposed mattress edge reached the mattress in both runs. The reporter's loadout had a sword and shield.

In an uncapped run, Rynn walked to the bed, jumped forward onto the mattress, and landed at Y 161367. Two standing jumps from the mattress reached Y 161679 with the weapon sheathed and Y 161676 with the club drawn. Jumps from the side and two clear spots on the same room's floor reached Y 161686 through 161693. The shorter rise from the mattress shares the room's absolute height limit within the frame sampling variation. Previous PAL asset inspection found the mattress, bed frame and four posts, with no overhead mesh or collision leaf. The reported blocked approach remains unverified. [Issue #34](https://github.com/ChristopherVR/Drakan2PC/issues/34)

## #37 Alchemist shop

The awning, shop sign and street tree place the exterior screenshot at the south entrance of the shop. With Rynn staged on the center of the awning, normal movement carried her west past the visible roof edge at `(474612, 163568, 484613)`. The roof terrain layer 275 continued supporting her over the grass. Rynn remained visible, drew and sheathed, and could jump. Walking farther south dropped her to street layer 272 for eight points of fall damage. She could move and jump after landing. This confirmed support beyond the visible awning edge. The reporter's path to the failing pose remains unknown.

At the lower entrance, all 1,268 live samples across the tested camera swings and weapon toggles had a view layer that listed Rynn's terrain layer. In a separate run, Rynn walked in from the street, drew and sheathed in both corners, cycled camera modes, jumped, and walked deeper into the shop. All 812 samples in that run kept her layer visible and her health at 84. Movement and weapon toggles also worked along the upper workroom walls. The reported invisible-player lock remains unverified. [Issue #37](https://github.com/ChristopherVR/Drakan2PC/issues/37)

The Release `scene_geometry` and `view_layer_policy` tests passed. The geometry test also passed on live snapshots from the mattress and the awning edge. Local runs are under `build/harness/issue34-bed-*` and `build/harness/issue37-*`.

## #37 follow-up at 37 FPS

The Vulkan replay followed the street west of the sign and then walked along the outside wall. All 489 samples in `issue37-west-sign-37fps` stayed on street layer 272. Rynn drew and sheathed under the overhang, jumped and moved away at 84 health. A separate replay on the awning (`issue37-awning-corners-37fps`) caught the camera briefly switching to layers 272 and 274 with Rynn still on roof layer 275. All 583 sampled views could see her layer. A controlled drop from the awning lip brought her back through the shop entrance after ordinary fall damage.

The shop has two authored triggers (15581 and 15582) that send messages to visibility togglers 15583 and 15584. Those change the interior pieces and the exterior shell `Jades Tower` (15452). A debug placement from a save where the shop interior was hidden bypassed that transition. It put Rynn on outdoor layer 272 at roof height with the shell still enabled. She moved only a few units under movement input, and the camera clipped into the stone. Turning and moving refiled her to layer 275. This staged result is insufficient to reproduce the gameplay report.

With only character-motion 1.0.0 enabled, a street approach from the same save (`issue37-fresh-door-37fps`) crossed into the shop, eventually ran the visibility swap, and continued moving after the draw, sheathe and jump attempts. All 380 sampled frames kept Rynn at 84 health. The separate `issue37-entrance-quicksave-37fps` run wrote and reloaded a save beside the entrance. The first snapshot after load had view layer -1 during the load transition. Control returned, the camera resolved to a visible layer, and Rynn kept moving and jumping after the weapon toggles.

The candle niche, wooden post and stone steps in the reporter's first image match the seam at the foot of the lower stairs. The `issue37-shrine-stair-native-37fps` replay started from a save by that niche and crossed the 274/273 layer boundary under normal input while toggling the weapon and turning the camera toward the floor. Rynn stayed visible and ended at 84 health after jumping and walking farther up the steps. The companion `issue37-shrine-stair-37fps` verification run reported 65,535 modeled actor layer lookups with zero disagreements against the original lookup at its log checkpoint.
