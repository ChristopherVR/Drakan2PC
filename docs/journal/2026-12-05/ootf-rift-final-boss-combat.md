# Rift World final boss combat from Slot 33

The 21:05 Slot 33 quicksave had one dead head and three at 250 HP. The save carried the earlier 1.6 scale
and pit-height placement in the actor transforms. The three surviving heads restored with cell index `-1`,
so the lock search and collision queries could miss them. Their animation times stayed still while Arokh
moved around the arena. The inherited Giant controller fields also supplied incidental sounds.

The placed heads now use scale 0.27 and base height 100500 at the original X and Z coordinates. The PAL
runtime applies that transform to old saves and uses the native world-cell lookup to refile actors whose
saved bases lay outside every cell. The repaired save kept the first head dead. The other heads occupied
altar layers 140 and 144. The native lock-on sight ray aims at their raised necks. The class sound pass
maps the PC bite, damage, death, and ambient sounds and clears inherited Giant voices and footsteps.

The stationary heads use a breath wind-up and the converted Rift World projectiles. The PS2 projectile
launcher plays the launch, flight, and impact sounds. The original spray uses a PC-only launcher, so that
head uses the converted Chaos projectile. Native HP, death messages, and the encounter counter drive the
ending.

The native search sometimes discarded a visible head because its neck base was registered on another layer.
The arena lock fallback follows Arokh's heading, retains the active target ref, and uses the native reticle.
In one replay the counter disappeared while the third head was still alive. When the counter is gone and
all four heads have died, the runtime sends ON to timer 472. The game handles the five-second delay,
ending sequence, and credits.

The final installed-build replay, `build/harness/live-drive/rift-boss-slot33-end-to-end`, loaded the copied
Slot 33 through F8 in single-player. Scripted placement set up the firing positions. Normal input locked
onto each of the three surviving heads at 250 HP and killed all three. The timer was active after the final
death. The game reached credits screen 19 and exited cleanly. The pack kept save build
`493b53de681b8791`, revision 10. The original Slot 33 save SHA-256 remained
`AEDBBDB25E7F65876704B5F36807EF4DF650AB3C8D8A45AAA9E21B3A83F326C6`.

## Restore the fight below the altar

The 22:03 Slot 33 quicksave loaded Arokh at `(354379, 89414, 166868)` in the Rift chamber, layer 73.
All four heads were awake at full health, but the earlier repair put them above the solid altar slab on
layers 140 and 144. The authored positions surround the central Rift, and timer 474 wakes all four heads
after Delon's defeat cinematic. The cinematic leaves Arokh in the chamber below the slab.

The converter and runtime now anchor the heads at height 83000 in that chamber and keep their original
horizontal positions. The runtime moves the heads to layer 73 when it restores a save with the earlier
placement. Lock-on follows the animated head joint and checks the terrain sight ray. The heads can launch
breath attacks while Arokh is in range in the same chamber.
The regenerated pack changed only the Rift World level and kept the save build and revision.

The `rift-boss-chamber-installed-wake` replay defeated Delon with the playtest health option on and let
his scene end on its own. It returned control at `(341748, 91681, 191069)`. All four heads stayed hidden
through the scene and surfaced with 250 HP each when the timer fired.

The final build's `rift-boss-chamber-final-flight` replay loaded the 22:03 quicksave through F8, flew
forward, and locked onto a head using normal input. A head wound up and hit Arokh in layer 73. The
`rift-boss-chamber-final-ending-held` run used scripted firing positions and reduced a head from 250
to 150 HP with attack input. That run did not reach the credits. The original quicksave retained
SHA-256 `54E91E24C77AC229C8E5BABF57FF94FE506DC86B0B15A02AA9848DA5A5063DF7`.
