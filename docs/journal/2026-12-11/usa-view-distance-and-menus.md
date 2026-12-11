# USA view distance, item overlays and native menu typography

Both retail executables use the same fog record fields, layer stride, terrain list fields, camera fields and
heap semaphore contract. The shared View Distance and Far Scenery hooks translate the routines and globals.
The USA `SignalSema` entry is `0x4bd440`, which selects syscall 66. The neighboring function-map entry selects
`iSignalSema` instead. The far-land geometry reader takes the translated terrain object and uses the same
layer layout as PAL.

The Windows runs used the same Ravenshold start and `view_distance=1.50`. Both applied the same five fog
changes, including 45.00 to 67.50 cells. On both discs the farther draw expanded layer 108 from 64 to 116
visible layers and layer 366 from 66 to 101. Both allocated the widened list from the native heap and exited
cleanly.

The native item-overlay draw keeps the item handle in the same register and reaches the depth clear at offset
`0x844` from the start of its caller on both discs. The parts array, handle boxes, and projector use matching
fields. The shared hook translates the depth-clear entry and the render and engine globals.

Both Windows runs reached the native item-overlay clear during inventory use. The stock-item replay did not
grow a rectangle. The multipart coverage policy passed with synthetic part boxes.

Native selected labels use matching widget fields. The loading fonts share the text and measurement routines,
and each disc's profile supplies the three loading call returns. USA's loader chooses its alternate label
from the screen mode. PAL can also select it using an engine flag that its loader alone reads.

Native title, inventory and save reload replays exited cleanly on both discs. Traces reached both loading
label draws with font slot 1 and positive right-aligned positions on the 512-pixel PAL and 640-pixel USA canvases.
The profile and graphics tests also checked that the relocated terrain root supplies the same layer identity.

## Native inventory typography capture

The native text routine uses the same argument registers and font record stride on both discs. Its
indirect glyph call returns at offset `0x3c0`. The inventory capture uses the profile's font records,
extended character table, current screen, and view. Both Windows inventory replays captured both
fonts and hundreds of text and glyph events. They reported the PAL 512×512 and USA 640×448 native
views and exited cleanly. The captures remain under `build/`.

## Camera layer and terrain lookup

The camera and terrain lookup share the same object fields on both discs. The paired camera caller, actor
reinsertion caller and neighboring-cell probes keep their return offsets within their native functions. The
profile supplies each caller's entry address and the engine context.

The Surdana alchemist replay started from independently relocated native cards. The camera's layer included
Rynn's layer in all six RAM samples on each disc as she moved off the landing and into the grounds. In terrain
lookup verification mode, each build compared at least 65,535 predictions with the original routine and
reported zero differences and zero verification yields. The camera rule's correction cases are covered by
the synthetic policy test.

## Direct New Game level path

The editor's direct level launch and campaign selection now share the New Game path rewrite in `drakan_game.cpp`.
The level-load hook places the resulting path at offset `0x2000` in the profile's speech text buffer. PAL uses
`0x5b5d20` and USA uses `0x5b6520` for that buffer. The profile generator requires the address for the lifecycle hook.
Native save restores keep their saved level path.

Both Windows builds started New Game from the title with `DRAKAN_START_LEVEL=Level 4A - Ravenshold` and
`DRAKAN_START_LEVEL_FROM=Level 0 - Intro`, using matching D3D11 settings and fresh test cards. Each skipped the
intro level, loaded Ravenshold under its own name, wrote Slot 33 with F5, and loaded that slot with F8. The native
load, write, and restore events succeeded and both runs exited cleanly. A second matched pair used the editor's
automatic-input flags and returned to gameplay after the restore on both discs. An earlier USA attempt with the
installed settings loaded Ravenshold but missed the scripted gameplay milestone. Actor placement, host-triggered
exits, and campaign-pack play remain open.
