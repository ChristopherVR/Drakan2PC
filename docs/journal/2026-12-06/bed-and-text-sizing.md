# Surdana bed and text sizing

## Bed Fancy

The PAL object list starts Bed Fancy 7625 hidden. Vis Toggler 15533 links to it and the other interior furnishings. Walking north through detector 15534 at `(449536, 161536, 494592)` flipped the live bed flags from `0x18001040` to `0x28000041` and brought the furnished room into view. Starting beside the bed coordinates bypassed the detector. Those runs showed an empty room even on a fresh PAL game with zero active mods.

The visible model includes the red mattress and tall posts. The PAL display-list and polygon mesh inspection found no canopy, and the collision leaves contain the base, posts and end pieces.

The successful approach started in the hall at `(454050, 161010, 490090)`, walked south and east to the entrance at about `(456537, 161010, 490718)`, then turned north and lined up on the exposed side of the mattress. On WebGPU/Vulkan, a standing jump beside the bed rose 609 units. Jumping first and moving forward in the air landed Rynn on the mattress at `(456259, 161368, 489154)`, 358 units above her starting height. A second jump carried her off the far side and back to the floor. The reported overhead collision remains unverified. [Issue #34](https://github.com/ChristopherVR/Drakan2PC/issues/34)

## Dialogue and modern UI text

The dialogue size uses the existing guest subtitle draw scope in the shared D3D11 and WebGPU renderer. It sizes the bitmap glyphs, shadows and background together and uses the guest's line breaks and timing. A separate modern UI size applies to the theme's font sizes after the active skin is loaded. Both settings default to 100% and accept 75% to 140%.

A matched two-line subtitle injected through the game's own dialogue function rendered at 100% and 140% on D3D11 with 4:3 content and on WebGPU/Vulkan at 16:9. The modern pause labels grew in both runs while the panels held their layout. All six focused HUD, skin and settings tests passed. Preprocessing confirmed that the software renderer's settings host does not reference the hardware dialogue hook. The reporter's Russian font pack was unavailable for the replay. [Issue #35](https://github.com/ChristopherVR/Drakan2PC/issues/35)
