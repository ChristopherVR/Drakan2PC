# Volcanic invisible bridge

The 16:43 Order of the Flame quicksave loads Rynn beside lever 710 at `(54652, 128555, 46472)`. The lever has already fired. The saved `Death Mage Invis Morph` (625) has reached the end of its 0.1-second transition, and terrain layer 701 has the raised vertex heights of source layer 703. The live quicksave and the private replay copy both have SHA-256 prefix `BF7140CB0F4E`.

Walking straight out from the saved position dropped Rynn into the gap. The bridge entrance is reached by backtracking to the Death Mage coffin, riding it up and following the upper passage. The original bridge is invisible. Eight hidden movers (1049–1056) place the `Ice Effect` along the bends, where falling white particles mark the path. The installed pack retains the mover and effect class references. The replay showed no guide particles at the bridge entrance and had no `Ice Effect` actors at the eight marker positions. [Original PC route](https://cdn.nivoli.com/the-spoiler/ACTION/Surreal/drakan.2.html)

On a private copy, the test driver placed Rynn at the coffin-side entrance and walked the full path with ordinary movement. She reached `(37618, 127559, 56330)` on the rune-room side. Placement skipped the return from the lever to the coffin and ended before the crossing. Screenshots and movement samples are in `build/harness/live-drive/volcanic-bridge-crossing-stock`. The straight walk from the lever is in `build/harness/live-drive/volcanic-bridge-walk2-stock`.

The raised layer has the following footprint viewed from above. Each `#` is one terrain cell. Enter from the right and follow the connected cells to the left.

```text
                          #####
                          #   #
Rune room  <--------- ### ##  ### <---------  Coffin passage
                        #  #
                        ####
```

## Particle repair

The PAL mover constructor creates the Ice Effect. Its triangle selector compares squared distance against the linear spawn radius, rejects both faces of the hidden pad, and destroys the effect. Squaring the radius lets it use the pad's original geometry. The converted class also leaves the PS2 `Textures` list empty. With a valid emission surface, the native system still rejected every particle because it had no sprite.

The runtime waits for the initial actor cleanup, restores one effect per bridge marker, and enables particle updates on the hidden owners. It uses a neutral white sprite from the native FX bank when the effect has no texture. The fix is scoped to Volcanic and uses the campaign's existing mover positions, effect class, and collision.

The deployed build loaded a private copy of the original 16:43 Slot 33 with F8. All eight emitters accepted both pad faces and produced live particles at the saved position. The replay placed Rynn at the bridge entrance for matched screenshots. White particles were visible there and after an F5/F8 round trip on the private copy. The captures and trace are in `build/harness/live-drive/volcanic-particles-white`. The original quicksave and installed campaign pack retained their starting hashes.
