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
