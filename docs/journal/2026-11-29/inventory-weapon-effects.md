# Inventory weapon effects and Ice Arrows

The inventory reads a melee weapon's secondary generator, hit effect and life-steal field from its live
properties. For bows and quivers it checks the linked projectile. Secondary descriptions cover the known
disc generators, which the Order of the Flame conversion also uses. The resolved resource has a level-specific
bank number, so the secondary lookup checks the generator class and uses the object ID within that bank.

The Original Equipment page draws the descriptions below the native stats and charge count. Modern Equipment
and the quick strip read the same effects from the snapshot and show them on the item card. The existing menu
language selects one of the five translations.

The imported Ice Arrows use the `Freeze Arrows` ammo class and carried model 7020, FreezeQuiver. The Grotto
replay showed the quantity in a blank cell. Changing the icon index to the Drakan 2 quiver's value and testing
two alternate preview orientations left the cell blank. Substituting model 5276 produced a visible quiver
with the same pickup and stack. The loader now selects StandardQuiver for this matching imported class.
The class ID, ammo reference and pack save identity are retained.

The focused `gameui_test`, `gameui_screens_test` and `mod_test` suites pass. The Windows play folder for
verification is `dist/weapon-effects/DrakanPC`. A Grotto quicksave made on the previous build already
carried ten Ice Arrows. Loading a copy in the patched build showed the quiver in the Original and Modern
grids. The Original item preview also drew the quiver. The Sword of Ice showed both freeze descriptions
with five special charges in Original, Modern and the quick strip. Drakan 2's native Ice Blade showed the
special description in Shiverbane. Captures are under `build/harness/weapon-final-*`.
