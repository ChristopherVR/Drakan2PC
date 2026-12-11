# Multiplayer character assets from both discs

The desktop builder generates the character previews and motion pack from the selected disc. The motion tool verifies
the boot ELF, uses its hash in the cache signature and writes the matching disc profile into the pack manifest.

The PAL and USA ISOs each produced 15 character previews and a motion pack with 6,147 matching data entries.
Each pack had 219 clips per rig for 14 rigged characters. The rebuilt PAL pack has the same data entries and
manifest as the previous PAL release pack.

Both incremental Windows builds installed 15 previews and activated the motion pack in their own play folder.
Each build loaded the pack with content hash `28306eff511800af`, restored a pre-existing quicksave from its own disc,
returned to Surdana and exited cleanly. The multiplayer menus, ghost actors and networking have separate checks in
the [parity reference](../../reference/regions.md).
