# Order of the Flame quiver drop at the Rift Crystal

Quicksave Slot 33 (`EE359F427225`) carried a Long Bow and 10 Flaming Arrows. The bow's saved preference was Magic
Arrows. Original Inventory and the native details used by Modern Inventory displayed that preference before the
bow was drawn. The next draw selected the Flaming Arrows that Rynn was carrying.

The native nock path (`0x20f9c8`) attaches the inventory quiver itself to Rynn's skeleton. The inventory drop
removed the stack from its cell and started drop physics with the attachment still active. The actor kept
following Rynn. Dropping the bow released the attached quiver after its drop physics had already started, and
the stack travelled out of reach. Dropping an unattached quiver on the same save left a recoverable ground item.

The inventory drop now calls the native quiver detach (`0x210b58`) before starting drop physics. It clears the
nocked projectile and uses the native nock path to load another carried quiver if one is available. Bow details
use the same quiver lookup as the HUD and firing path. Modern Inventory confirms Equip against the bow's
selected quiver. Its durability bar and the carried arrow count are displayed separately.

The replay used private copies of Slot 33. Rynn recovered all 10 Flaming Arrows after dropping the active
quiver. A second replay picked up 10 Explosive Arrows already placed in the Rift Crystal level. Switching
between the two types preserved both counts. Firing consumed one Explosive Arrow. Dropping the remaining
nine switched the bow back to Flaming Arrows, and the next shot consumed one from that stack. Original
Inventory showed zero arrows after dropping the last stack and could pick it back up. A separate replay
recovered the bow without the quiver. Modern Inventory showed zero arrows and 15/75 durability after pickup.

Recipes, RAM dumps and logs are under `build/ootf-ammo/`. The inventory reader and action tests cover
confirmation of a quiver switch with both counts unchanged.
