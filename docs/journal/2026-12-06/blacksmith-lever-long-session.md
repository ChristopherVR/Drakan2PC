# Blacksmith lever after a long Surdana session

The deployed PAL build (`aa32a1fe`, Direct3D 11) loaded a copied save with two levers already pulled. The third lever was pulled in the same session, leaving counter 17104 at 1. The replay continued through Surdana with 33 inventory opens. Near the blacksmith, a short forward walk put Rynn within 286 units horizontally of lever 17100, and the mouse lined her up with the lever before native Use.

The late pull occurred about 5 minutes 41 seconds after the first gameplay snapshot. Guest RAM showed lever 17100 change from ready to pulled, counter 17104 drop from 1 to 0, and door 16731 unlock. Input frames continued for more than 20 seconds after the pull. The door was open when inspected, and the process exited cleanly. All 11 snapshots had consistent allocator bin links.

`PS2X_WATCHDOG_DUMP_DIR` was set for the entire run. The watchdog reported no stall and produced no dump. The reporter's intermittent failure remains unresolved. The recipe and live input transcript are in `build/harness/issue33-confirmed-run`, and the log, screenshots, and RAM snapshots are in `build/harness/issue33-confirmed-d3d11`. [Issue #33](https://github.com/ChristopherVR/Drakan2PC/issues/33)

## WebGPU via Vulkan

The first Vulkan stress route reloaded Surdana during forced placements, which restored the counter to 2. The replacement run pulled the third lever once and cycled the inventory at that spot. Three intermediate RAM snapshots confirmed the counter remained at 1. The level-loaded message appeared only at the initial save load.

After about 5 minutes 15 seconds from the first gameplay snapshot, native Use pulled blacksmith lever 17100 last. The counter reached 0 and door 16731 opened. Input frames continued for over 20 seconds after the pull, all 12 RAM snapshots had consistent allocator bin links, and the game exited cleanly. Watchdog capture remained enabled and produced no dump. Evidence is in `build/harness/issue33-uninterrupted-vulkan`, with the recipe and live input transcript in `build/harness/issue33-vulkan-uninterrupted-run`.
