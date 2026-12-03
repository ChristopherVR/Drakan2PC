# Succubus Lair harpies drop below the bridge

The 14:58 Order of the Flame quicksave in Slot 33 (`98D35EE98C13`) loads at `(69146, 221485, 171036)`, just before the first bridge. The replay used the installed PAL executable, pack build `493b53de681b8791` at save revision 10, and a copied memory card. It selected Order of the Flame before pressing F8.

## Reproduction

Walk forward through the entrance. Detector 1773 wakes both harpies, objects 1771 and 1772. Both start at Y 222000. Within the first sample after activation, both are near Y 214990 with the hover clip playing. Rynn is still on the approach at Y 221474. Stopping on the bridge and placing Rynn on either side kept the harpies below the upper path for the rest of the replay. With god mode disabled, Rynn stayed at 26 HP while on the bridge. In a repeat that continued off the bridge, Rynn died on the lower floor.

The original and converted terrain both have gaps in the upper layers at the two spawn points. The lower ceiling at the original spawn points is Y 215000. The harpies' first waypoints are directly overhead at Y 226000. Both waypoints specify flying and ignoring collisions. The replay establishes where the drop occurs. The engine step that sends the harpies below the upper layers still needs to be identified.

## Diagnostic changes

Raising the class flight floor to 4 and raising the level's flying AI ceiling to 300000 in separate pack copies did not prevent the drop. Moving the two invisible walls away also reproduced it. Reducing the minimum flight distance to zero let one harpy reach its initial waypoint in one run. It then returned to Y 215000. Moving the perches and waypoints to the upper ledge kept some samples above the floor, but the actors still dropped off its edges. In a fresh level with both placed on the broad upper landing and their waypoint links removed, both stayed on the landing in the grounded idle animation. Neither attacked during that replay.

The copied quicksave retained both original spawn positions when only the level file changed. The position trials therefore also changed the two creature records in copied saves. The original quicksave and graphics INI matched their initial SHA-256 hashes after testing.

The unmodified replay is under `build/harness/ootf-lair-harpies-walk`. The bridge placement run is under `build/harness/ootf-lair-harpies-bridge`. The recipes and the position reader are under `build/ootf-lair-harpies`.

## Runtime fix and replay

The native flying AI reads Level Properties field 122 as its ceiling. Slot 33 restores 200000 for that field and 300000 for the authored player flight ceiling in field 120. With the old value, both harpies chose Y 199488 as their target and stayed below the bridge. The earlier level file trial left the saved override in effect. With the corrected ceiling alone, they could climb again after an initial drop to the lower ceiling.

The PAL runtime corrects the template ceiling after fresh level loads and save restores in Succubus Lair. It also raises the two dormant bridge harpies from Y 222000 to 224500 at their authored X and Z coordinates. The new height clears the edge of each perch at takeoff. The native waypoint and combat handlers drive the encounter.

The installed build loaded the original Slot 33 on a copied card. Rynn walked to the detector and stood at the bridge entrance. Across 42 position samples while Rynn was alive, every sample over a solid upper bridge or landing cell cleared that surface by at least 1302 world units. The other samples were over gaps. The harpies fired their native `Suc Attack 2` projectiles. Rynn's health fell from 26 to 16 and another volley killed her while she stood in the same spot.

A second run used invulnerability to keep Rynn alive for the save check. F5 saved after both harpies took flight. F8 restored the fight, and both harpies continued along the bridge and fired. The original Slot 33 and graphics INI still matched their initial hashes. The runs are under `build/harness/ootf-lair-harpies-installed-fight` and `build/harness/ootf-lair-harpies-installed-reload`. The recorded positions and health are in `build/ootf-lair-harpies/installed-flight-and-health.txt`.
