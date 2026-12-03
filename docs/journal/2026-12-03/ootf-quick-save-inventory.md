# Order of the Flame quick-save inventory

Rift Crystal slot 33 reproduced the edge-on Speed Bow and the blank Invulnerability Potion in Modern Inventory.
The Speed, Heavy and Long Bows share the native wooden longbow model. The converter now sets the same Y-up,
X-side inventory orientation on all three. Converted Magic Potion models now get the strip display list needed
by the inventory renderer, including the original chrome flask.

The local pack update changed the Resources model archive and the three bow class records. It kept save build
`493b53de681b8791` at revision 9 and retained all archive members. The normal executable loaded a copy of slot 33
with F8. Both items appeared in the Modern item grid and detail pane, and in the Original item grid. All 879
format tests and the TypeScript check passed.

## Inventory audit

All 13 carried items on the replayed save displayed a preview and could be selected. Rynn could switch between
the Lightning Axe and Mithril Axe, equip the Speed Bow, and select both Flaming and Explosive Arrows for it. The
Invulnerability Potion was assigned and consumed through quick slot 3. The Fire and Ice Crystals each spent a
charge and spawned its own effect. They share a mana-jar model in the port, while the PC resource bank has
distinct meshes and textures for them.

A later copy of slot 33 had ten carried items, including Plate Mail in place of Banded Mail. All ten drew in the
inventory grid. Its Lightning Axe instance had zero current and maximum special charges. The original PC class
and the installed class both specify five charges, and the installed class has a secondary generator. The save
record is 590 bytes, below the existing charge repair's 594-byte threshold. The save already records revision 9,
while the charge repair is stamped revision 7. The same secondary input left the saved axe at 0/0 and took a
separately restored copy from 5/5 to 4/5. All save experiments used private copies.

Of 124 converted inventory classes checked in the installed pack, the Ring of Invisibility was the only one
in the checked categories whose model lacked a strip display list. The ring was blank when loaded into a
private copy of the save. The full converter rebuild made it visible edge-on. The ring was absent from the
player's replayed inventory.

Screenshots, the class inventory, and RAM evidence are under `build/ootf-item-icons/`.

## Remaining fixes

Fire, Ice and Lightning Crystals now use their original models with the existing crystal effects and item classes.
The Fire and Ice detail previews render orange and blue respectively. The Ring of Invisibility uses its original
mesh with a strip draw list and XY inventory orientation. It shows the opening through the ring in the grid and
detail preview. The screenshots are `followup-previews.png` in the evidence directory.

The converter reissues weapon charge rules at revision 10. The game accepts the 590-byte records covered by those
rules. A normal F8 load of the copied revision 9 quick save restored the Lightning Axe to 5/5. Its special attack
spent one charge, and F5 then F8 showed 4/5 with revision 10. The pack retains build `493b53de681b8791` and all saved
class and level object IDs. The player's quick-save file was used only as a source for local copies.

## Crystal sprites and self-damage

The PC inventory draws a 2D sprite for each crystal. Its bitmap-number table resolves bitmap 6 to `Dragon.rrc`
texture 4135, and the inventory subtracts one from the item's icon index before choosing a 32-pixel tile. Both
converter entry points now extract those sprites for the modern inventory and quick inventory strip. The loose
items and use animation still use the converted world meshes.

On a copied Rift Crystal quick save, the Lightning Crystal took Rynn from 100 to 79 HP. The native damage trace
identified the exact generator spawned by the crystal as the source of the hits. The same replay with crystal
effects disabled left Rynn at 100 HP. The runtime records the caster of each spawned crystal effect and uses the
native ignored-hit result when that effect hits its caster. The filter checks the live actor and instance. Other
damage stays on the native path. Reloading or changing levels clears the recorded casts.

Replays from a copied Rift Crystal quick save after the fix consumed one charge each and spawned the Fire, Ice and
Lightning effects with Rynn at 100 HP throughout. The three inventory sprites were checked against the extracted
PC tiles in the running Modern Inventory. A separate replay of the newer quick save cast Lightning at 43 HP and
still had 43 HP after the effect.
