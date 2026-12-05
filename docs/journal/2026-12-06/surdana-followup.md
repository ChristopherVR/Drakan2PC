# Surdana reproduction and scene geometry

## Blacksmith lever

The WebGPU/Vulkan run loaded a PAL save with two levers already pulled. Native Use on lever 16759 took counter 17104 from 2 to 1. Native Use on the blacksmith lever 17100 took it from 1 to 0, and treasure-room door 16731 opened. The game exited cleanly. All seven guest memory snapshots from this replay had consistent forward and backward allocator bin links. A separate four-minute session exercised level movement and inventory without a guest stall. The final Use input missed the lever in that longer run.

The reported stall PC `0x4ac960` is in the guest allocator's backward free-bin search. The replay called `0x43d028`, the last address in the reported watchdog history, once during F8 save loading. The report's trace leaves the allocator's live bin, chunk and requested size unknown. A watchdog RAM and register dump from the failure would allow direct inspection of those values. [Issue #33](https://github.com/ChristopherVR/Drakan2PC/issues/33)

## Alchemist stairs

Rynn walked in from the street, opened the door and saved beside the candle shelf. On WebGPU/Vulkan, drawing and sheathing while crossing from floor layer 274 to stair layer 273 kept her visible and at 84 health. A sharp turn briefly put the camera on layer 274 while Rynn stayed on 273, then the camera returned to 273. The same crossing and turn stayed playable with the camera fallback disabled. A further walk up the stairs with a downward camera angle and another draw also stayed playable.

Forcing placement from the street onto a raised floor could make Rynn fall and die before any weapon input, so the replay used the naturally reached shelf save. The current PAL build ran with `drakan-character-motion` 1.0.0. The reporter's `ru-translation` commit and `russian.draft` 0.3.3 were unavailable locally. The exact failing pose and build remain unverified. [Issue #37](https://github.com/ChristopherVR/Drakan2PC/issues/37)

## Scene geometry

On MSVC 19.52, placement construction of two equal `gsr::surface::Triangle` records over differently filled storage left seven different alignment bytes. The incremental versus rebuilt scene assertion and both renderers' ray caches compare entire records with `memcmp`. Making the alignment bytes explicit and zero-initialized preserves the 156-byte layout and makes equal records compare equal. The regression test constructs equal records over different storage patterns. The full Release runtime suite finished with 187 passes and six skips. `scene_geometry` also passed against the live Surdana RAM snapshot from immediately after the blacksmith pull.
