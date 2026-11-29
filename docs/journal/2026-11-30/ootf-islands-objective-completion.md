# Order of the Flame Islands objective completion

The modern map struck through the Elemental Amulet, Bell Hammer of Alwarren, and Rift Crystal on the player's Islands quicksave. All three journal records had type 2 (map and journal), enabled 1, and completion 0. Rynn carried none of the three. The Islands briefing enables their markers together through timer 6080.

The modern UI now reads completion from the saved quest row at offset `+0xc`. The converted objective table uses enabled markers for discovery objectives. The three acquisitions use the actual quest flag or a matching key carried by Rynn. Their lock codes are 150 for the amulet, 20 for the hammer, and 7 for the Rift Crystal. The pause screen can follow Arokh's rider link to read Rynn's keys while mounted. An objective backed only by possession can reopen after the item leaves the inventory.

The screen tests cover enabled acquisition markers with the three items absent, acquisition when Rynn carries a key on foot and mounted, and discovery records carried over from earlier levels. The RAM reader test passed against the Islands map capture. In the rebuilt game, the same quicksave shows all three acquisitions open on the map and pause screen. Earlier discovery objectives still show as complete. Save and screen captures are private under `build/islands-quest-status/`.
