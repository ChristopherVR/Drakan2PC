# Arokh's alternate poison gas breath (right click)

Report (real play): with the converted Order of the Flame poison gas breath chosen, right click (MOUSE2 = CIRCLE) does
nothing. The breath entry's alternate is -1 (journal 2026-11-28/gas-breath-visuals.md).

## Cause

PC data (`Resources.odb`): the "Poison Gas Power up" 3097 (and the Quickening and multiplayer copies) has Weapon "Main
Poison Breath" 3037 (engine 8) and Alt. Weapon "Alt Poison Breath" 3291, **engine 70**: the Weapon Projectile fields plus
`Max Bounces` 5 and `Bounce Sound`. No auto fire, 0.5 s reload, 35 energy, 10 s life, gravity 0.25, spin 2.5, the same
"Poison Gas Trail" smoke, "Poison Gas Light", the poison ball model 3674, impact "Poison Flash" (engine 125).

The disc has engine 70 too: RESOURES "!! Spike !!" 12678, the same 42 fields. The converter's engine list
(`ootfclass.ts` `ENGINE_LIST`) did not list 70, so the PC class was dropped as "needs a model" and every reference to it
stayed empty (`REFERENCE_ENGINES` called it a PC-only "poison breath"). The power-up's Alt. Weapon was 0, and AddBreath
stored -1 as the entry's alternate.

Other converted breaths (installed pack, RESOURES power-ups): ice has its alternate (converted "Alternative Ice Weapon"
18244), lightning the disc pair (`0x29ef` / `0x29f0`), magma the fire stand-in (fireball / flame stream, as
`BREATH_STAND_INS`). Only the poison gas was missing one.

## Fix

* Converter (formats `187a9a5`): `ENGINE_LIST` lists 70 "Bouncing Projectile" (weapon); `REFERENCE_ENGINES` drops it. The
  PC class is cloned from "!! Spike !!" with every PC value (5 bounces, bounce sound, the trail and light, sounds) and the
  converted poison ball (model 8033, as the main breath). Pack: RESOURES 18673 "Alt Poison Breath" (and 18674 for the
  multiplayer copy); "Poison Gas Power up" 18135 and "Poison Gas Quickening Power On" 18671 now carry Alt. Weapon
  `0x48f1`. "Poison Flash" (engine 125) has no PS2 class and stays out, as for the main breath.
* Runtime (`drakan_dragon_breath.cpp` `fixBreathAlts`): a breath taken with an older pack keeps alternate -1 in the save.
  Every PadMgr update with the controlled dragon (Order of the Flame, outside the arena), an entry with alternate -1 whose
  Weapon is RESOURES 18299 "Main Poison Breath" (`0x3477b`) gets the resource of 18673 (`0x348f1`, engine `0x10046`). The
  word is in the dragon's list, so the next save keeps it. Log: `breath 1 (weapon b86, record 3477b): alternate -1 -> cfc
  (record 348f1)`. The ids are the pack's, kept by `--previous`.

Pack converted with `extras.py ootf ... --play dist/DrakanPC --force` (save build `493b53de681b8791` kept, "2 class/object
ids added"), from a clean copy of the formats commit (the shared tree held another session's uncommitted `ootfclass.ts`
change), and installed with `Build-LocalGame.ps1 -Incremental -ModDirectory build/poison-alt/ootf-work/mods`.

## Evidence (`build/review/poison-alt/`, the owner's settings, card copies only)

* `before_old_pack_right_click_nothing_sheet.png`: before, right click with the poison chosen shows nothing (left click
  shows the gas).
* `new_pack_fresh_take_right_click_gas_sheet.png`, `new_pack_right_click_gas_full_frame.png`: Wartok, crystal taken with the
  new pack (`DRAKAN_MODS` test folder), right click breathes the green gas cloud. `new_pack_alt_projectile_watch.txt`
  (`DRAKAN_PLAYTEST_WATCH=class=10046`): each right click spawns a class `0x10046` projectile that flies off at about
  16000 units/s, spins, sinks under its gravity and comes to rest; it lives about 10 s.
* `installed_old_pack_save_fixed_right_click_gas_sheet.png`, `installed_old_pack_save_log.txt`: a Wartok save that took the
  crystal with the previous pack (`card-oldtake`), installed exe and pack: the fix-up line, then the right-click gas and the
  `0x10046` projectiles.
* `installed_grimstone_owner_save_alt_fixed_sheet.png`, `installed_grimstone_right_click_gas_full_frame.png`,
  `installed_grimstone_log.txt`: the owner's Grimstone Mines save (the mounted copy `gas-breath-real/cardmounted`): HUD
  icon and alternate fixed, `wheel -1` to the poison, right click breathes the gas and spawns the projectile.

## Not verified

* The bounces: the watch samples once a second and showed the ball sink and stop, not a bounce.
* Damage: no creature was hit. The PC "Damage Effect" (FX "Poison Gas Damage Effect D", engine 69, 5 per second for 2.5 s)
  has no PS2 class and stays empty for both poison breaths, so a hit does the class's 5 damage only.
* The ball in flight and the puffs along its path are not drawn, as for the main breath (the other open item of
  gas-breath-visuals.md); only the cloud at the mouth is seen.
* The owner's current card: its newest save is now Ruined Village (slot 3, on foot), so the fix-up was run on the
  Grimstone copy from 28 November instead.
