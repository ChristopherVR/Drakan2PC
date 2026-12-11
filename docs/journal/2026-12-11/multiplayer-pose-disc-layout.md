# Weapon holders in multiplayer pose samples

The weapon holders inside Rynn's player record are at `+0xeb4` (right) and `+0xe90` (left) on PAL and at
`+0xeb0` and `+0xe8c` on USA. The pose reader and the character appearance and PvP code now use the offsets
from the disc profile.

The paired Surdana gameplay captures resolve the right-hand dagger to resource `0x33cbc` on both discs.
The paired inventory captures resolve both held resources to `0x3379d` and `0x31bc9`. Reading the PAL offsets
in the USA captures resolved both hands to zero. The pose unit test checks that a shifted layout returns
different live items in each hand. The paired mounted captures also show Arokh and Rynn linked to each other by
the same registry references through `+0x4d8` on each actor.
