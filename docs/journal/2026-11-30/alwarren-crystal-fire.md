# Missing flames around Alwarren’s barrier crystals

The 13:46 Order of the Flame quicksave in Slot 33 loads beside Barrier Crystal 216 and clasp 2000.
A replay of the copied save on the installed build shows the crystal and the surrounding skulls with no flames.
All four nearby `Alwarren Magic Flame` emitters are present in the live world.

The converter carries over flags `0x100` on emitters 1233, 1234, 1244, and 1261. The flag that lets the PS2
engine show the fire is clear. The PC class starts on and specifies 1,000 damage per second.
Repeating timers 1890, 1891, and 1892 link to those four emitters.

The converter’s **Magic flame rings round the barrier crystals** option defaults to off. When enabled,
it turns on 52 emitters that start active and have no incoming links. It also clears their damage.
The four emitters next to crystal 216 have timer links and keep their original flags.
See [the converter option and prior tests](../2026-11-15/ootf-ps2-style-props.md).

The save replay is in `build/harness/alwarren-latest-crystal-fire`. The copied card and level audit are in
`build/review/alwarren-crystal-fire`.

A private level build set the visible flag and cleared damage on the four timed emitters. A fresh load of
that level showed the fire and the timer state changed in RAM. The same build loaded from the 13:46
quicksave with the flags and damage state from the save. All five captures over 20 seconds showed
dark emitters. A level edit alone cannot restore the fire in that checkpoint.

The fresh load and quickload comparison is in `D:/Codex-Alwarren-Crystal-Fire`. Both runs quit cleanly.

## Runtime fix and replay

The PAL runtime sets the visibility bit after level load and after save restore. It targets class 43 emitters
within 2,000 world units of Alwarren's six barrier crystal placements. It clears damage on the emitters it
restores and preserves their on/off state. The native timer and trigger links continue to drive that state.

The deployed executable loaded copies of the 13:46 and 13:51 Slot 33 saves with the installed pack. Both
replays had 91 visible, zero-damage emitters across the six crystals. Two emitters of the same resource class
outside those areas kept their state. The four emitters beside crystal 216 each switched on and off during
the 13:46 replay. Rendered captures show the fire pulsing, and Rynn's HP stayed at 36 throughout. The
installed 13:51 quicksave matched its original SHA-256 after the runs.

An empty-card start with the installed pack also restored the same 91 emitters.

The replay logs and captures are in `D:/Codex-Alwarren-Crystal-Fire/fix-original` and
`D:/Codex-Alwarren-Crystal-Fire/fix-current`. The checks are in
`build/review/alwarren-crystal-fire/verify-fix.py`.
