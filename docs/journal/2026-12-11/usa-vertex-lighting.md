# Native per-vertex model lighting on both discs

The packed-normal getter and the model relight routine use the same object fields, light-set layout,
stack offsets and registers on PAL and USA. The call to the getter returns at offset `0xdf0` within
the relight routine on each disc. The signed-normal scale has the same value at its relocated address.
Both profiles now use the same native loop and require all three addresses at configure time.

The standard Windows builder deployed both profiles. The same D3D11 Ravenshold recipe started from
separate empty cards at 30 FPS and exercised movement with verification enabled. The final periodic
reports compared over 14,000 vertex-colour words per disc against its native guest routine with zero
differences. Both runs exited through the recipe. Private logs are in `build/harness`.
