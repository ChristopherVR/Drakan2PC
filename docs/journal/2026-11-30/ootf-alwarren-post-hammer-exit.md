# Arokh stays grounded on the route out of Alwarren

The 15:11 Order of the Flame quicksave in Slot 33 loads with Rynn mounted at about
`(266835, 49697, 393585)`. The Bell Hammer of Alwarren and Elemental Amulet occupy
inventory cells 6 and 21. This ledge is on the route back to the Islands. The
earlier waterfall takeoff fix covers a ledge around `(541179, 99191, 477461)`.

Space sets Arokh's takeoff command at instance `+0x50c` to `1`. He stays grounded
because bit `0x1` at `+0x590` is set. Forward movement works. In a separate replay
at the saved position, clearing just that bit in the test process let Space lift
Arokh about 3,800 world units. This isolates the flight restriction from the
input binding and native clearance check.

Walking across city detector 3063 toward the bell chamber called the native
flight setter with `0`. Walking back toward the exit passage called it with `1`.
The converted level has no matching detector to clear the restriction in the
Lightning Crystal chamber or lower return waterway. The PAL grounded dragon
controller now clears the bit on terrain layers 1169, 1091, and 200. These
cover the crystal chamber, cistern, and approach to the exit ramp. Terrain IDs
distinguish those floors from the stacked city geometry. The native takeoff
check still handles clearance.

The deployed build loaded a copy of the 15:11 quicksave and took off using Space.
It climbed about 9,500 units after both a title quickload and an in-game
quickload. The upper waterfall save also took off in both replays. A later
checkpoint from 15:35 at `(276034, 48741, 460384)` reproduced the failure in
the Lightning Crystal chamber (layer 1169). The chamber's power-up at
`(273408, 56785, 457728)` sits well above the floor. With the fix, the later
save climbed about 5,500 units on title load and 7,900 on quickload, and W moved
Arokh forward in flight. Both saves retained the Bell Hammer. At a test point
in the connecting tunnel on layer 230, Space left Arokh grounded. Walking out
onto the waterway on layer 1091 cleared the flag before the next takeoff request.
The live quicksave hash matched before and after the deployment.

Mounted tests stopped at the water or on the bank. On foot, Rynn could get
farther along the river and west to the base of the steep ramp around
`(247900, 50700, 374000)`. The tests did not find a walkable route up that ramp.

On a private card, placing the party at the exit detector let the game load the
Islands and write its normal transition save. The Bell Hammer and Elemental
Amulet carried over. The first crossing also carried the takeoff restriction
into the Islands. The recovery run cleared that bit before the crossing. Its
Slot 7 reload retained both items, and Arokh took off after walking forward out
of the entrance tunnel. The archive is under `build/alwarren-bell-hammer-recovery/`.
The original Slot 33 save retained its hash. Runs and RAM samples are under
`build/harness/alwarren-bell-hammer-*` and `build/harness/live-drive/bell-hammer-*`.
