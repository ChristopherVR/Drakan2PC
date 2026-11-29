# The OotF bow HUD uses the quiver count

The player reported 20 arrows in the inventory and 75 on the bow. The right HUD orb read the drawn bow's current
durability. The bow's maximum durability is also 75 in the tested save. The quiver holds the arrows that the bow fires.

## Where the numbers come from

The PAL HUD draw (`0x3ac540`) resolves the drawn bow or crossbow through `0x49e2d0` and loads `instance +0x14` at
`0x3add94`. It decodes the value and sends it to the orb's number draw (`0x3ae5b8`). The modern inventory labels the
`+0x14` and `+0x18` pair **Durability** for external-ammo bows.

The native firing path checks `bow +0x14c`. If that field is `-1`, `0x49cc78` calls `0x49cac8` to find the quiver.
The inventory reads the quiver's stack count from `instance +0x2c`. A single item can cover multiple inventory cells.
In the Grotto save, slots 23 and 24 both pointed to the same quiver.

## Reproduction

On a private copy of Grotto quicksave slot 33, one shot took the quiver from 4 arrows to 3. The HUD went from 59 to
58, matching the decoded durability in both RAM dumps. The bow's maximum stayed at 75. This quicksave had a smaller
quiver than the 20-arrow inventory in the report.

The earlier Grimstone Mines captures show the same behavior through empty. The quiver went from 6 arrows to 3 to 0.
The HUD and decoded durability went from 61 to 58 to 55. The quiver disappeared on the last shot while the HUD still
showed 55. See [the last-arrow investigation](../2026-11-28/bow-spam-lockup.md).

## Fix

For a drawn external-ammo bow in OotF, the HUD runs the native quiver selector and passes that stack's count to the
orb. The selection matters when the player carries several arrow types. The orb stays in ammo mode when the selected
quiver runs out, and its number draw displays zero. The hook writes the count to the HUD's stack and leaves the weapon
and quiver data alone.

## Replay after the fix

The native number draw received 6, 5, 4, 3, 2, 1, and 0 in Grimstone Mines. The screenshots show zero after the last
shot and after another fire attempt. At zero, the RAM dump shows no selected quiver and 55 durability on the bow.
In Grotto, one shot took both the quiver and the HUD from 4 to 3.

The screenshots, RAM dumps, recipes, and traces are in `build/review/bow-counter/`.
