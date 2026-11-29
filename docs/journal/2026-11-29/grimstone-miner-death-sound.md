# Grimstone miners' death sound

The Order of the Flame classes `male slave`, `male slave2` and `male slave3` leave `Death Sounds` empty. All three
point to PC NPCS animation 1897. Its `0x0501` header names sound 518 in the same database, `SL_death`. The converted
animation keeps the movement, so the clone inherited an empty death-sound list and died silently.

When a miner has no class death sound, conversion reads the original animation header and passes its sound to the
existing class-sound converter. The converted creature's native death handler plays it. The rule applies to the three
miner classes and gives authored class sounds precedence.

A copied Grimstone save provided miner 2408 for the before-and-after melee test. The baseline registered lethal
damage from 4 to -1 HP without a death playback request. The updated pack played `SL_death` exactly once on
the lethal hit against miner 2408 and exactly once on the lethal hit against miner variant 2425. Both runs loaded
the copied save and quit cleanly. The third class is used by an already-dead miner in Grimstone Mines, so its
sound was checked in the class record. The formats suite passed 856 tests, including synthetic coverage for
the animation sound reference and the precedence of an authored death-sound list.

The tested update was installed locally. It appends the death sound to the existing sound bank and updates the
three miner classes. The pack manifest and all other archive entries keep the same contents, including the enemy
sound and animation records. Test runs and generated packs are under `build/review/miner-runs`,
`build/review/miner-pack` and `build/review/miner-install`.
