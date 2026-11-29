# Windows menu controller input

The Windows overlay relied on Dear ImGui's XInput reader. It queried slot 0 and refreshed controller availability when
its window handler received a device-change message. Drakan's overlay filters window messages when the game owns
input, so the menu could miss a newly connected controller even when gameplay was already polling it.

The overlay now feeds ImGui from Drakan's XInput reader. The reader caches empty slots for a second. The menu can
accept input from another slot while the last controller is idle. Navigation still goes through the screen's key gate
and repeat rules. A fresh input event changes the prompt device, and a navigation repeat leaves it alone.

In the staged Windows build, a virtual Xbox controller attached after the title opened took XInput slot 1 while slot
0 was occupied. Its D-pad moved from New Game to Multiplayer, its left stick moved to Options, and A and B opened
and left Options. Frame captures showed Xbox icons after controller input and keyboard hints after keyboard and
mouse input. Nineteen input, settings and game UI tests passed. The RAM fixture test skipped.
