# Invincible and fall damage

## Before the fix

On the PAL PC build in `dist/DrakanPC`, a fresh game in Surdana reached the death screen after a scripted drop from y 219764 to y 164521. The debug menu logged Invincible switching from OFF to ON before the drop. The original PS2 cheat listing reports the same limitation. [PS2 cheat listing](https://gamefaqs.gamespot.com/ps2/451207-drakan-the-ancients-gates/cheats)

Fly climbed and descended with Space and Q. Turning it off while Rynn was still about 310 units above the starting ground ended that run. On the next run, she descended to ground level before turning Fly off and stood on the same ground with a full health orb.

## PC port fix

The port now checks the native Invincible flag before the landing routine writes Rynn's health. Both the original controller code and the debug menu set the same flag. The hook identifies the landing call to the health setter by its return address, `0x2fc620` on PAL and `0x2fc558` on USA. The USA addresses match the region maps.

The rebuilt PAL executable was tested in Surdana on fresh cards. Each run placed Rynn at `(465987, 219764, 460554)` with Invincible on, then repeated the drop from that point after switching it off. Health came from the game's RAM before and after each landing.

| Input | Invincible on | Invincible off |
| --- | --- | --- |
| Original controller code, with the debug menu disabled | 100 → 100 HP | 100 → −381 HP, then the death screen |
| Debug menu toggle | 100 → 100 HP | 100 → −381 HP, then the death screen |

The run logs, screenshots and RAM dumps are under `build/harness/fall-cheat-probe/fixed-controller-toggle/` and `build/harness/fall-cheat-probe/fixed-menu/`. The 15 region profile tests passed. Live play was verified on PAL.
