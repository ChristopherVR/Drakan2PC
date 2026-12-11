# Wide terrain on PAL and USA

The two disc executables contain identical instructions at all 42 wide terrain patch sites. USA places these sites
0x60 bytes earlier. The region configuration generator translates the function entries and carries eight explicitly
verified patch sites outside the indexed function ranges. The runtime selects the same variant through the build
profile.

The Windows play-folder builds started Ravenshold with wide terrain enabled. Both installed 12 replacement functions
covering 374 runtime table slots and reported a 32-texture limit per chunk. The same movement recipe captured
Ravenshold at entry and after walking through the level, then exited through the script on both discs. This replay
used stock terrain.

A second paired run used the terrain writer to paint 20 native textures into a chunk of Surdana layer 195 near
the vendor. The serialized chunk held exactly 20 references on each disc. Each test pack targeted the disc its
terrain came from. The pack manifest selected the wide layout even with `DRAKAN_TERRAIN_WIDE_CHUNKS=0`.

Both Windows builds loaded their own Surdana quicksave, displayed the painted terrain and moved Rynn roughly
1,112 native units before exiting cleanly. The PAL quicksave required its existing character-motion pack, which
was enabled alongside the terrain fixture. Private evidence is under `build/harness/usa-parity-wide-paint` and
`build/harness/pal-parity-wide-paint-restored`. Other targets still need a paired wide terrain pack replay.
