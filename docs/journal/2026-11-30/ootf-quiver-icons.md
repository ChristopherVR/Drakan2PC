# Original Order of the Flame quiver art

The Modern inventory copies its item pictures from the native item draw. The baseline
[arrow and bow matrix](ootf-arrow-bow-matrix.md) found three blank quivers and six that drew the stock
Drakan 2 model. Modern and Original Inventory showed the same result.

A paired Alwarren replay used the six models and textures from the PC Resources bank. The first variant
imported those models without strip display lists. All nine quiver entries drew blank in Modern Inventory.
The second variant used the converter's rigid draw-list path, including square textures where required.
All nine entries drew in the same grid. The item previews for Flaming, Magic and Ice Arrows also drew.

The converter now applies that path to quivers and defaults to the PC model for plain Arrows. Flame,
Explosive, Magic, Ice and Poison preserve their own artwork. Plain Arrows and the three energy quivers
use the same source model in the original game. The loader still substitutes the stock model for the
known older Magic and Freeze quivers when their imported models lack a display list.

The prototype captures `modern-rigid-models/quivers.png` and `modern-without-lists/quivers.png` are
under `build/review/ootf-arrow-icons/`. The focused native mod test, the formats typecheck, and all 872
formats tests passed.

The rebuilt and installed pack contains a strip display list for each of the six original quiver models.
The installed pack kept save build `493b53de681b8791` at revision 9 and retained the full default data
for all nine quiver classes, including their projectile references. With the save compatibility check
enabled, the deployed game loaded the copied Alwarren quicksave in both inventory modes. All nine
quivers appeared in both grids. Modern Inventory also showed each quiver in its item preview. Both
replays exited normally.

The installed captures are `deployed-modern/quivers.png`, `deployed-modern/quiver-previews.png`, and
`deployed-original/original_quivers.png` under the same evidence directory.
