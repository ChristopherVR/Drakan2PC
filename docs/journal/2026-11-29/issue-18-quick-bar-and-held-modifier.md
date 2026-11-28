# Controller quick bar release and held directional modifier

The reporter tested commit 440fafc6 and listed what still breaks.
[Controller feedback](https://github.com/ChristopherVR/Drakan2PC/issues/18#issuecomment-7242610948)

## Quick bar (hold Quick Inventory, browse with the right stick)

Reported, Standard scheme:

1. Releasing on a consumable did not use it. Confirming with the Attack button drank it, but the bar then went back to
   the native step pattern.
2. L1 while holding R1 also stepped the bar natively, and from then on the right stick no longer browsed it until the
   bar faded out.
3. Releasing on the weapon already in Rynn's hand did nothing and left the bar open with the native pattern.

Cause: the release only committed a *different weapon* (`index != start` and a weapon), and while the bar was held the
game still received its own step (L1, R1, D-pad Left / Right) and confirm (Attack, Crouch) buttons. Two ways to drive
the same bar fought each other.

Change (`[gamepad] quick_bar_stick = 1`, the default):

* While the stick owns the held bar, `hookPadRead` holds the bar's other buttons released in the game's sample
  (`g_quickBarMask`: L1, R1, D-pad Left / Right, the scheme's Attack and Crouch, minus the Quick Inventory button).
  Only the right stick's steps reach the bar.
* The release always commits: `QuickSlotDriver::tick(..., fromBar = true)` confirms the highlighted item with the
  scheme's Attack. Weapons are drawn, the drawn weapon is put away (native `33f630` on an equipped record), consumables
  are used. A hotkey (1..5) still never puts a drawn weapon away.
* When nothing can be used (empty index, a refusal, the list changed under the request) the driver presses the
  scheme's Jump (`0x4011`, the bar's native "close without use") so the bar never stays open after the release.
  With `player+0xab0 & 0x8000` the bar ignores its own buttons, so the driver leaves it to fade.

With `quick_bar_stick = 0` the old behavior stays (the native buttons, and the release equips only a different weapon).

The reporter also asked that Attack only attacks while the bar is held. Attack is now held released while the bar is
held, so it cannot confirm. It does not attack either, because the native handler treats Attack as the bar's confirm
while the bar is shown.

## Held directional modifier

Reported: with every mode the stick had to return to neutral between attacks, unlike the D-pad, where holding a
direction makes every attack go that way. The reporter expects "Hold" mode to turn the left stick into the D-pad while
the modifier is held.

Change (`[gamepad] directional_attack = modifier`): while `directional_modifier` (L2) is held with a drawn melee
weapon, the left stick is centered and its 8-way direction is sent as D-pad bits on every sample. The first held
sample is neutral (the analog command must release before the D-pad presses; an Attack pressed with it waits one
sample). Releasing L2 gives the stick back to movement at once. `tap` and `always` are unchanged. The settings label
is now **Directional attack modifier**, and the mode is **Hold modifier**.

## Verification

* `gamepad_combat_test`: engage sample, held direction, repeated attacks without neutral, a direction change between
  attacks, release mid-swing, an attack pressed with L2, scheme C.
* `quick_slots_test`: the native bar model now puts an equipped weapon away and closes on Jump. A release on the
  drawn weapon puts it away and closes the bar, a release on an elixir uses it and closes it, a release with nothing
  to use, past the list or while refused closes it with Jump, and a hotkey still leaves a drawn weapon alone.
* All runtime tests pass. Not yet checked in game with a controller.
