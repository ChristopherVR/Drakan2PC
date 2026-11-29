# Order of the Flame weapon secondary attacks

Right-click blocked with the Sword of Ice drawn in Grotto slot 2. The original sword has five charges and points to
`Ice Shield FX` (engine 119). The converted class had an empty `Secondary Attack Object`. The earlier Sword of Flame
fix ran only when the PC effect already had a direct PS2 class mapping.

The converter now chooses a native generator before ordinary class reference relocation. The retail source uses
three engines for melee secondaries across the 23 levels. The level objects override charge counts in two places and
inherit their secondary effects from the weapon classes.

| PC effect | Native generator |
| --- | --- |
| Engine 90 fire ring | `!! Fire Ring Gen !!` |
| Engine 90 ice ring | `!! Rynn's Ice Ring Gen !!` |
| Engine 96 lightning charge | `!! Lightning Secondary Gen !!` |
| Engine 119 ice shield | `!! Frost Secondary Gen !!` |

The generators use Drakan 2's effect settings. The Ice Blade generator produces its frost shield. The Lightning
Blade generator fires seeking bolts with its own timing.

The full conversion emitted nine melee records with valid generators. Four had empty references in the installed
pack. They were the Sword of Ice, Lightning Axe, and the multiplayer Crypt of Defense and Thunder Hammer. The local
pack update took those four reference values from the new conversion. It kept save build `493b53de681b8791`, save
revision 6, and the other installed entries.

A fresh Sword of Ice spawned the native shield (runtime class `0x10077`) and used one charge. In Alwarren, Krukta's
Axe used its lightning secondary and went from 25 charges to 24. Slot 2 still blocked with the converted class fixed
because its saved sword instance stored zero for both the current and maximum charges. The slot repair restored
those two values to five in the sword record. A replay with the installed pack and a copy of the repaired slot
spawned the shield and spent one charge. The original slot, pack, and replay recipes are under `build/grotto-ice/`.

## Automatic repair on load

The converter now records a save revision with the charge field index and default for converted melee classes with
a secondary attack. The save loader checks the Resources database and class before inspecting a weapon record. It
restores charges only when the current and maximum counters both encode zero. A spent weapon still has a nonzero
maximum, so it stays spent.

The charge counters start `0x7c` bytes from the end of the melee record. The object override block starts at `0x5c`.
The old Alwarren save stores Krukta's Axe's 25-charge override in that block. The loader can recover the authored
count from the weapon record when carried to another level. The original Grotto save has no charge override and uses
the Sword of Ice's five-charge class default. Loading serves an upgraded copy. Saving through the game writes the
current charges and revision.

The 23-level conversion emitted nine charge rules and kept save build `493b53de681b8791`. In the staged game,
the old revision 6 Grotto and Alwarren saves both started with zero current and maximum charges. After loading,
casting once, and quicksaving, the Sword of Ice had 4/5 and Krukta's Axe had 24/25. Both new saves recorded
revision 7. The runtime test also covered an exhausted weapon with a nonzero maximum and an explicit zero-charge
override. Replays are under `build/harness/weapon-charge-migration-grotto/` and
`build/harness/weapon-charge-migration-alwarren/`.
