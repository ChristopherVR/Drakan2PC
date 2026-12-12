# Ravenshold cave remount

[Issue #50](https://github.com/chrisvjrooyen/Drakan2PC/issues/50) reports a running game with no movement,
strafe or dismount after visiting the Grull camp and mounting Arokh. There was no save, build number, disc region
or exact location. The reproduction below uses a Ravenshold cave with the same symptoms.

## Reproduction

Run the following from the repository root with the default mouse sensitivity and an isolated new card.
The recipe places Arokh for landing and Rynn for the return approach. The game handles the dismount,
the walk toward Arokh and the remount.

```sh
python scripts/harness/play_run.py --level 4a --name ravenshold-remount --recipe scripts/harness/recipes/ravenshold_remount.txt --env DRAKAN_WORLD_RATE=60 --env DRAKAN_PLAYTEST_GOD=1 --env DRAKAN_VIEW_LAYER_TRACE=1
```

At (840000, 145705, 998600), Arokh stands on layer 564. That layer lists 563 inside the cave.
Layer 563 does not list 564. Turning the camera during the mount puts it inside the cave while the
dragon stays outside. The view determines which layers the game updates.

* On the previous PAL build the mount state at Arokh's `+0x94` stayed at `0x20` during strafe and forward
  input. After the 600-update delay the view correction logged 563 to 564. The mount finished and Cross
  dismounted Rynn. Without the turn, she remounted, strafed, moved and dismounted normally.
* With `DRAKAN_VIEW_LAYER_FIX=0` on PAL and USA the same turn left Arokh at the same coordinates through strafe, forward,
  Cross and another forward press. The view stayed on 563 and the mount state stayed at `0x20`.
* Landing facing away from the cave on PAL also stalled with the camera inside, 4406 units from Arokh.
  The landing state stayed at `0x8`. Facing the other way at the same position allowed a normal landing.

## Change

The follow camera now checks the current controlled actor when the native view would exclude it.
With live dragon control and a valid layer it can retry from Arokh's layer during the handoff.
The 5120-unit range covers both the measured 2419-unit mount camera and the landing camera with some
room for follow lag. Scripted cameras, menus and on-foot control retain the previous limits.
No input, animation flags, position or save data are rewritten.

## Verification

Two runs of the rebuilt Windows PAL game kept layer 564 during the turn. The mount state cleared before
the strafe input in both runs. In the first run Arokh moved from x 840000 to 842539 during the strafe
and reached z 1008410 moving forward.
Cross returned control to Rynn and she walked another 5500 units. The separate landing test also
finished with Rynn on foot and able to walk. All runs used isolated test cards.

The PAL and USA camera checks were also compiled against their generated profiles and run over the
captured states. In both sets of stalled remount samples the decision at the start of the placement
delay selected 564 even when given 563 as the repeat result. The USA check used snapshots from
the earlier executable. Only PAL was rebuilt and played with the change.

The `view_layer_policy` test covers the mount turn, landing distance, a visible neighbor, missing actor
layer and the limits on the exception. The runtime suite had 188 passes, seven data-dependent skips
and no failures. The disc test and the world and pose readers passed separately with local data.
The generic inventory reader test expects an on-foot or open-inventory snapshot. It passed on the
three on-foot samples. The four mounted samples returned the documented `ReadStatus::Dragon` outside
inventory on a separate check.
