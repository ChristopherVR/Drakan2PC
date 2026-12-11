# Local multiplayer replicas on PAL and USA

The disc profiles supply the actor factory, Rynn and free-camera handlers, torso-channel and attachment
functions, and the audio and shadow return sites. The same replica module runs at the PadMgr boundary on
each Windows build. Its pose reader uses the disc's weapon holders.

Saving with a replica initially crashed on both discs, including an unarmed replica. The native controller
array at engine `+0x488` still held the retired actor after the kill-list flush. In the traced USA run,
the actor occupied entry 2 of 47 before and after that flush, and the controller at actor `+0x50` had
changed to zero. The next scene update called through it. Deferring the flush to the native save writer
produced the same failure.

The replica's destruction handler now removes its handle from that frame's controller array before
teardown. Attached weapons are detached before they are released. The paired Windows mirror runs spawned an
armed Rynn replica in Surdana, preserved the controlled actor and rider links, moved, and wrote Slot 33.
They respawned the replica after the save, removed it before the native quickload, and respawned it again
after loading. Both runs exited cleanly. The private logs and RAM captures are in
`build/harness/{pal,usa}-parity-ghost-mirror-scene-fix`.
