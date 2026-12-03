# Missing miniboss weapon drops in Order of the Flame

## Grungle

The 17:12 Slot 33 quicksave (`EB2E0323A750`) loaded through F8 on a copied memory card. Rynn was beside the dead Grungle in Succubus Lair. Object 3404 had −211 HP. The level registry and Rynn's inventory contained no Grungle's Hammer. The original PC level gives this enemy the hammer as a `Weapon Object` override, and the item is marked droppable and usable by Rynn. The [original PC walkthrough](https://gamefaqs.gamespot.com/pc/61696-drakan-order-of-the-flame/faqs/7852) describes collecting it after the fight.

The installed conversion links object 3404 to Grungle's Hammer (Resources 18684). Its NPC class 7094 sets PAL field 190, `Drop Weapons When Dead?`, to `No`. The PC NPC field named `Drop Weapon?` is a separate field in the PAL class layout. Class conversion matches field names and leaves PAL field 190 at its template value. The campaign's gold-and-trinket switch controls a separate routine.

Private direct-start tests used the same room geometry, a one-HP Grungle and a placed Lightning Axe for Rynn. Normal melee input killed Grungle in both variants. The `No` setting suppressed the drop. With field 190 set to `Yes`, the existing hammer entity became a world pickup. A second pair of runs placed Rynn within reach and used the normal pickup control. F5 recorded the hammer at 75/75 durability only in the `Yes` run. The RAM traces and private quicksaves are under `build/harness/live-drive/ootf-grungle-confirm-*` and `ootf-grungle-pickup-*`.

## Other encounters

The source and converted object lists across 12 campaign levels exposed two more cases to check. The Grimstone Mines Crimson Knight (object 1432) carries the Flaming Sword and has mode `No`. The Succubus Lair Ebon Knight (object 3246) carries Mourn Bringer and uses mode `Invisible`. Its authored `Death Items Discarded` list carries the blue potion alone. The PC walkthroughs describe both swords as post-fight pickups. Neither sword was checked in a live kill replay. [Flaming Sword encounter](https://gamefaqs.gamespot.com/pc/61696-drakan-order-of-the-flame/faqs/2541) and [Mourn Bringer encounter](https://gamefaqs.gamespot.com/pc/61696-drakan-order-of-the-flame/faqs/7852).

This review used test packs and copied saves. No installed game data or player save was edited. The source and converted data comparison is in `build/ootf-miniboss-drop/campaign-audit.txt`.
