# Alwarren quick inventory and cave shadows

Loaded the latest Order of the Flame quicksave (slot 33, Alwarren) from a private copy using the deployed PAL
game. With D3D11, 3840 × 2160 borderless, auto internal scale, DLSS off and ray-traced shadows enabled, the potion icon
briefly showed a bright rectangle of cave wall as the camera turned. The rectangle matched the icon's depth clear.

The native 3D icon clears a rectangle of the shared depth buffer before drawing the item. The renderer waits after
EndWorld for late world geometry, then resolves lighting before the HUD writes colour. The icon clear has every
colour channel masked, so it could overwrite world depth before the resolve. DXR then processed that rectangle
without the original receiver depth, which made the unshadowed cave wall show through.

The shared D3D11 and WebGPU draw path now resolves a pending world before that depth-only clear. The draw is an
untextured sprite at zero depth, with colour writes masked, the depth test set to ALWAYS and depth writes enabled.
The native water scope still allows its late world draws. The D3D11 hardware regression submits the same kind of
clear and checks that the resulting world matches a world resolved before the HUD. A depth-masked control leaves
the resolve pending.

The deployed D3D11 build reproduced the camera and potion sequence cleanly with shadows on. A second run hot-slotted
the Sword of Ice alongside the potion on the save copy, then cycled sword → potion → sword with camera movement.
Both icons drew cleanly. The `world_readback`, `hud_page` and `item_overlay_policy` tests passed. Captures and recipes
are in `build/harness/alwarren-render-*`.

Deeper in the cave, ray-traced shadows darkened the floor, walls, Rynn and torch flame. In one run on the rebuilt
game, the same resting camera view alternated between shadows on and off three times, with ray reflections and
modern water enabled throughout. Steady two-second presentation samples were about 31–34 fps with shadows on
and 95–100 fps with shadows off. The 4096 × 4096 DXR compose stage was about 23 ms with shadows and 2.5 ms without
them in the settled windows. Turning shadows off restored the torch-lit appearance. The ray-shadow pass still
needs separate work on the cave lighting and frame rate.
