# Native per-vertex model lighting on both discs

The packed-normal getter and the model relight routine use the same object fields, light-set layout,
stack offsets and registers on PAL and USA. The call to the getter returns at offset `0xdf0` within
the relight routine on each disc. The signed-normal scale has the same value at its relocated address.
Both profiles now use the same native loop and require all three addresses at configure time.

The standard Windows builder deployed both profiles. The same D3D11 Ravenshold recipe started from
separate empty cards at 30 FPS and exercised movement with verification enabled. The final periodic
reports compared over 14,000 vertex-colour words per disc against its native guest routine with zero
differences. Both runs exited through the recipe. Private logs are in `build/harness`.

## Extra point lights on models

The light-set builder and both colour packing call sites use the same arguments, light slots and
candidate record fields on PAL and USA. The two call returns keep offsets `0x8c0` and `0x4f4` in their
respective render routines. Each profile supplies the five translated addresses needed by the feature.

At `model_lights=16`, both Windows Catacombs runs found models affected by up to six lights. Both
folded more than 14,000 point-light contributions into the native four-slot set. Each replay agreed
with the guest's accepted-light counts for every completed search and exited cleanly. The separate
Rift Crystal masonry cadence hook still needs an Order of the Flame parity check.
