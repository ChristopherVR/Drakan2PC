# Islands tower crystals

The Islands level places six `Crystal Magic` turrets of engine class 37. The slot 2 save contains five. It omits the crystal
at tower 3115, object 3198. The installed pack placed the surviving crystals, but the engine drew empty brackets.

The converter imported the rigid `EvilTowerCrystal01` model with its green texture, but skipped the `0x0211` strip display
list for class 37. The PAL disc's `Tower Crystal` class uses the same engine class and its model carries that list.
`ootfpropdraw.ts` now requests the display list for converted turret models through the existing rigid draw path.

The rebuilt pack adds display lists to the Islands and Rift World tower crystal models. The two lists are the only
resource changes in the installed pack. Save build `493b53de681b8791` still uses revision 8. A replay on a copy of slot 2
showed the green crystal at object 3200 and empty brackets where object 3198 was absent. The original slot 2 save kept
the same SHA-256. The formats suite passed all 870 tests.
