# Quick Inventory mouse wheel

With the Quick Inventory bar open, the default wheel bindings sent the item-cycle commands `0x4034` and `0x4035`.
The bar handles previous and next through the native D-pad commands `0x4015` and `0x4016`. The input module now
checks whether the bar is shown after the native pad update and routes wheel events for those two item-cycle commands
through the bar. It resolves `ACT:` bindings against the live keymap before choosing the command.
[Issue #32](https://github.com/ChristopherVR/Drakan2PC/issues/32)

The Windows PAL build was tested in the Catacombs using a copy of the quicksave, with the gamepad disabled and
three items marked for Quick Inventory. These are the settled selection indices read from guest RAM.

| Input | Baseline | Fixed |
| --- | ---: | ---: |
| Q opens the bar | 0 | 0 |
| Wheel down | 0 | 1 |
| Wheel up | 0 | 0 |
| Q steps the bar | 1 | 1 |
| D-pad Left | 0 | 0 |

After closing the bar with Space, wheel down again sent the normal next-item command `0x4035`. The game runs used
D3D11. The WebGPU request fell back to D3D11 because this build has WebGPU disabled.

The `input_test` regression failed on both wheel directions before the fix. It passes with `input_ini_schema_test`,
`quick_slots_test` and `gamepad_combat_test`. The input test also checks the original mounted breath callbacks,
including multiple notches and both edges.
