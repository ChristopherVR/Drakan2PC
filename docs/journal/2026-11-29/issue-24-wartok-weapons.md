# Missing Wartok weapons in Order of the Flame

[Issue 24](https://github.com/ChristopherVR/Drakan2PC/issues/24) reports that the Ruined Village cellar Wartok approaches Rynn
without its bottle and never strikes. Object 1399 is a Purple Orc whose level record overrides `Weapon Object` with the
`battle jug` melee class. The placed objects and ODB defaults previously supplied the converter's class plan. The jug
appears only in the level override, so parameter relocation wrote an empty reference.

The converter now discovers class references in object overrides before allocating classes and converting models. It uses
the object's class ODB dependency table and follows each referenced class's own defaults. Default references are still
discovered first so existing classes retain their allocation order.

| Level | Restored weapon overrides |
| --- | --- |
| Ruined Village | 1 battle jug |
| Wartok Canyons | 4 Troll Maces and 1 Troll Hammer |
| Grimstone Mines | 7 Troll Maces and 4 Troll Hammers |
| Grotto | 3 Troll Maces and 5 Troll Hammers |
| Succubus Lair | 1 Grungle's Hammer |

The audit compared creature weapon overrides against the retail source and the converted level and class files. Alwarren
object 346 has a separate reference to a missing class in the source ODB, so no weapon could be recovered for that object.

The 23-level rebuild kept save build `493b53de681b8791`. On Windows with D3D11, the play harness placed Rynn within melee
range of the cellar Wartok after the opening scene. The old pack left Rynn at 100 HP. The rebuilt pack showed the Wartok
swinging its jug and took Rynn to 90 HP. The game quicksaved and quit cleanly. Logs, captures and private cards are in
`build/review/issue24`.

A quicksave made after approaching the unarmed Wartok loaded with the rebuilt pack and kept its saved equipment state.
The converter fix takes effect when the level instantiates the creature. A separate diagnostic copy of the quicksave
restored the enemy's saved weapon reference and Rynn lost 20 HP after loading. That experiment changed only the copied
save and does not run during an ordinary load.

## Review against the installed pack

On `main` at `52993123`, a 23-level conversion against the installed pack kept build `493b53de681b8791` at save
revision 6. The installed pack had an empty `Weapon Object` reference for object 1399. The rebuilt pack resolves that
reference to `battle jug`. The converter regression test for override-only classes passed.

On Windows with D3D11, the installed pack reproduced the unarmed Wartok. A fresh Ruined Village run with the
rebuilt pack showed the jug. After reloading a quicksave from that run and walking closer, Rynn took a 10 HP hit.
A quicksave from the installed pack also loaded with the rebuilt pack, but its Wartok remained unarmed. The runs used
copied or empty memory cards. The captures and logs are in `build/review/issue24/audit-*`.

The converter change entered `main` in `7f888617`, after the [v0.1.49 release](https://github.com/ChristopherVR/Drakan2PC/releases/tag/v0.1.49).

## Existing quicksave repair

The converter now adds a `save_restored_npc_weapons` rule for object 1399 using the weapon class from its converted
placement. The 23-level rebuild kept build `493b53de681b8791` and opened save revision 7. The game's memory-card read
filter resolves the weapon database and fills the saved weapon field when the NPC class matches and the field is empty.

The control quicksave came from normal campaign play on revision 6. On Windows with D3D11, F8 loaded it with the old
pack and Rynn stayed at 100 HP. The rebuilt game and pack loaded a second copy, displayed the battle jug, and took
Rynn to 70 HP. The WebGPU run also ended at 70 HP. F5 wrote revision 7 with weapon reference `0x348f9`. The source
quicksave retained its original SHA-256. The runs are under `build/review/issue24/baseline-campaign-reload`,
`repaired-campaign-d3d11`, and `repaired-campaign-reload`.
