# Surdana issue rechecks on aa32a1fe

These replays used the deployed PAL build from `dist/DrakanPC` and copies of local saves. The executable SHA-256 was `89CD6839BE4F9E69E7BAC0F864AA21220A012C61F1292C2158895A6B90267CF3`. Run logs, recipes, screenshots, and RAM snapshots are under `build/harness/issue33-latest-*`, `issue34-latest-*`, and `issue37-latest-*`.

## #33 Blacksmith lever stall

Native Use completed the last two levers in both Direct3D 11 and WebGPU/Vulkan. Counter 17104 went from 2 to 1 to 0, door 16731 opened, and both runs exited cleanly. All seven Vulkan RAM snapshots had consistent allocator bin links. The separate four-minute Direct3D 11 movement and inventory stress run also exited cleanly and had consistent bin links. Its final Use attempts missed both levers, so the long session did not exercise the reported pull. [Issue #33](https://github.com/ChristopherVR/Drakan2PC/issues/33)

## #34 Bed Fancy

Starting from a save in the furnished room, Rynn walked beside the exposed mattress edge. Standing jumps rose 667 units on Vulkan and 679 on Direct3D 11 at the original 30 FPS cadence. She jumped onto the mattress and cleared it on the next jump. The bed's visible flag stayed set in the RAM snapshots. A direct debug placement beside the bed did block a jump in one run. Walking to the same side from the loaded position restored normal movement and jumping, so the placement result is insufficient evidence of the reported overhead collider. The previous PAL mesh and collision inspection found posts, a base, and end pieces, with no overhead canopy. [Issue #34](https://github.com/ChristopherVR/Drakan2PC/issues/34)

## #37 Alchemist corner

On WebGPU/Vulkan at 16:9, Rynn walked through the exterior threshold, the lower hall, the stairs, and the upper workroom. She drew and sheathed along walls, at floor transitions, and in the workroom corners with a steep camera angle. Snapshots followed terrain layers 274, 273, 277, and 276. Rynn stayed at 84 health and could move after each attempt. The lower threshold and upper landing briefly put the camera and player on different layers without losing the floor or trapping the player. Terrain lookup verification during the stair run recorded 786,431 comparisons with no differences from the native lookup. The exact failing pose, the `ru-translation` build at `a0e347d`, and `russian.draft` 0.3.3 were unavailable. [Issue #37](https://github.com/ChristopherVR/Drakan2PC/issues/37)

`scene_geometry` and `view_layer_policy` passed. The geometry test also passed against the new Vulkan memory snapshot from immediately after the blacksmith pull.
