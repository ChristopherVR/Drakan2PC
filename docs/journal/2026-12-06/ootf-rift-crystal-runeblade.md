# Rift Crystal consumed by the Runeblade

User decision: when Rynn picks up the Runeblade in Volcanic, the Rift Crystal leaves her inventory. This is a
deliberate story change. The crystal's text calls it "a part of the Runeblade", the story combines the two, and the
Runeblade's blue pommel gem (drawn by the converted model) is the crystal. The PC data never removes it. No lock uses
its Lock Code 7, and no scene, exit or detector refers to it, so on the PC Rynn carries it to the end.

## Mechanism (formats `consumeItemsOnPickup`)

The converted Volcanic level gets one Trigger Detector box per Runeblade pickup (PC 2239 on the sanctum pillar, and
the unlinked 2946). Each box is two cells wide, centred on the blade, and set to Trigger Only, Rynn on foot, Initial
State Disabled, `Can be Triggered by Message ? = 1`, Detect Only Once, `Trigger Only If Carrying Item...` the Rift
Crystal and `Remove Item If Triggered?`. It has no links. This is the native mechanism the Bell Hammer uses.

Two details came out of play:

* **What enables the box.** The first version linked the box from the pickup itself. In an older save, the Runeblade
  is a saved record, and the record keeps the links the earlier pack gave it. The box was never enabled and the
  crystal stayed (run `rift-crystal-pickup12`). The pickup's Timer (2331, 1 second, ON) is untouched level data until
  it runs, so it reaches the box from the current pack. The Timer now enables the box, and the pickup only does so
  when it has no Timer (2946). Rynn is still on the pillar when the Timer fires, and the box removes the crystal then.
* **The box's object id.** Appended with the next free id (2972), the box collided with a uid in the 19:41 save: the
  game numbers the items Rynn brings into a level from the level's highest id up, and her Mourn Bringer was 2972. The
  save upgrade skips an id the save already names, so the box was missing. The boxes now take ids 1000 above the PC
  level's highest object id (3947, 3948). The id stays the same when the converter adds other objects.

The pack keeps save build `493b53de681b8791`. It opens save revision 11 with
`11 | OotF 11 - Volcanic | 3947 3948`, so an older Volcanic save gets both boxes when it loads.

## Save repair (`SaveUpgrade.cpp`, `drakan_save_guard.cpp`)

Saves made with the earlier packs still hold the crystal after the pickup. For a compatible OotF `.rsg`, the loader
removes the Resources Rift Crystal (class `0x4397`) from Rynn's raw inventory grid and her carried-item stream, as it
does for the spent Bell Hammer:

* Rift World: always.
* Volcanic: only when one of the save's Runeblade records (class `0x46b4`) is in Rynn's grid. Before the pickup the
  blade is a world object.

The Bell Hammer code became a shared `clearCarriedKey`. Rynn's record is now found by its resource and the `0x1000`
bit of its tag. The lower bits are object flags; the user's Rift World save has `0x10e9`, which the old exact
`0x1069` match missed. A save that also references the crystal outside its grid cell is left unchanged. The
Volcanic level-change state in Slot 33, which has the crystal selected as the current item, is such a save.

## Verification

Tests used a private copy of `dist/DrakanPC` without `textures/` (`build/rift-crystal/play`), the user's
`drakan.ini` as patched by `live_drive.py` (960 x 540 window, DLSS off) and `DRAKAN_PLAYTEST_GOD=1`. Runs are under
`build/rift-crystal/runs/`.

* **Pickup (`rift-crystal-pickup26`, private pack from the converter code as committed).** A copy of the 19:41 Slot 33
  Volcanic quicksave (`1898072C...`) loaded through F8. The save upgrade added boxes 3947 and 3948. The driver turned
  the platform, lit the torch with Arokh's fireball, landed, turned the platform back, pressed the archer's button and
  took the blade, with placements and real input. `inv_before.png` shows the crystal in the grid.
  `inv_after_pickup.png` shows the Runeblade and no crystal. Rynn's carry cells in RAM match: resource `0x34397` is
  gone and `0x346b4` is present. A quicksave and quickload kept that state (`inv_after_reload.png`).
* **Rift World save.** The repair was first run on a copy of the user's Rift World quicksave
  (SHA-256 `4e7d3d2c...`) through a scratch driver linking `drakan_hle`. It removed one crystal and kept the
  Runeblade in Rynn's grid. A second pass changed nothing. The pre-pickup Volcanic saves were left unchanged.
* **Installed build (`rift-final`).** The final pack was regenerated from the committed converter (save revision 11,
  build `493b53de681b8791` kept, `11 | OotF 11 - Volcanic | 3947 3948`) and installed with
  `Build-LocalGame.ps1 -Incremental -ModDirectory`, together with the earlier Runeblade glow and Rift World heads
  fixes. On a fresh private copy of the installed `dist/DrakanPC` (no `--mods` override), a copy of the user's Slot 33
  Rift World quicksave loaded through F8. The log reports `1 spent Rift Crystal(s) removed`. RAM has the Runeblade
  (`0x346b4`) and no crystal. `inv_rift.png` shows no crystal; `inv_eq.png` shows the Runeblade equipped.
  `heads_south.png` shows two serpent heads risen from the purple portal. `held_r1.png` and `sw2.png` show the blade's
  blue glow in Rynn's hand and mid-swing.
* **Original save.** `dist/DrakanPC/mc0_ootf/BESCES-50006Slot33/OotF 12 - Rift World.rsg` hashed `4e7d3d2c...faf`
  before and after all runs. Only copies were loaded.
* **Tests.** Runtime ctest (`runtime-tests` preset): 193 of 193 pass, data-dependent tests skipped. Formats: 893 tests pass.

Not covered: a new game played from the start through the pickup, the save with the crystal selected (left unchanged
by design), and any second Runeblade object in Volcanic.
