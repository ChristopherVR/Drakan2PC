# Wartok Canyons: the poison gas breath (HUD icon and in-flight look)

Report: after Arokh takes the poison gas Quickening crystal, the HUD breath orb stays the flame when the wheel selects the
poison, and the poison shot is heard but not seen in flight.

## HUD icon (fixed, verified)

The PS2 HUD (`0x3ad450`) shows the icon of the chosen breath entry (`+0x6a4` index into the 16-byte list at `+0x6a8`),
word `+8` of the entry. AddBreath (`0x27d6f0`) fills it from the power-up's PS2-only field `HUD Bitmap Index` (disc: fire
0, sonic 1, ice 2, lightning 3, darkness 4, a green orb). The PC Dragon Power-up has no such field, so every converted one
kept the template's 0: the flame for any breath.

Fix (formats `ootfbreath.ts` `powerUpHudIndex`, `ootfpipeline.ts`): after the class references are relocated, a converted
campaign power-up takes the icon of the disc power-up in the same ODB with the same Weapon or Alt. Weapon (Ice Powerup 2,
Lightning Power up 3, the "On" Quickening copies too), and a breath converted from the PC (only the poison gas has no
Drakan 2 class) the green orb 4. Inert crystals and arena power-ups keep theirs. The log lists each change (`breath icon:`).

Evidence (`build/review/gas-breath/`): `hud_poison_fire_poison_after_fix.png` (installed pack, the owner's settings,
`Slot33` copy: green after the take, flame after `wheel -1`, green after `wheel 1`), `installed_fix_green_icon_after_take.png`;
before: `before_fix_flame_icon_no_projectile.png` (flame throughout).

## The poison projectile in flight (partly fixed)

PC data (`Resources.odb`): "Main Poison Breath" 3037 is a projectile (engine 8) with model 3674 "Poison Ball" (0.15 lu,
pale green, UVs 1 to 2), a "Poison Gas Trail" 3290 sprite (engine 1, 16-frame puff, scale 2 to 4, growth 1/s, then Die)
released every 0.01 s, the "Poison Gas Light" 5009 and the "Poison Flash" 3457 (engine 125, no PS2 class, dropped). The
Alt. weapon "Alt Poison Breath" (engine 70) has no PS2 class and stays empty. On the PC the look is the trail of puffs.

Converted (RESOURES 18299): model 8033, Smoke Object 18534 (model 8086), Special Effect the light. In game the projectile
flies (watch `class=10008`: `e+8 = 0x31f61`, ~40000 units/s, visible bit set) but nothing is drawn.

Test packs (`DRAKAN_MODS`, records patched in a copy of the installed zip, runs `build/harness/gasb-t*`):

* The smoke object works on the PS2: pointing 18299 at the Sonic breath's smoke (14699) draws its rings (`gasb-t3`).
* Class 18534 with the sonic model 5993 and the sonic fields draws rings (`gasb-t6`); with its own model 8086 it draws
  nothing, whatever the fields, shading (`0x10000`, `0x10010`), texture count (16 or 1), normals, winding or texture
  (even the sonic texture): `gasb-t10a`, `t12b`, `t12c`, `t13a`, `t13b`, `t14`, `t16*`.
* Model 5993 with the converted gas texture draws green puffs (`gasb-t15`), and model 8086 with 5993's vertex, polygon
  and bounds records draws them too (`gasb-t17` with the sonic fields, `gasb-t18` with the PC fields, smaller).

Fix (formats `ootfmodel.ts` `discSpriteCard`, `ootfassets.ts` `discSpriteLayout`): the card of a converted sprite
animation (engine 1) is written in the disc smoke sprite layout (corners (-x,-y) (x,-y) (-x,y) (x,y), normals -Z, triangles
(1,3,2) (1,2,0), OBB without polygon lists), each corner keeping its PC texture coordinates. Pack rebuilt with
`extras.py ootf --play dist/DrakanPC --force` (build `493b53de681b8791` kept) and installed by `Build-LocalGame.ps1
-Incremental -ModDirectory build/ootf/mods`.

Not verified / open:

* With the installed pack and the owner's settings no puff trail is seen in flight (`installed_fix_inflight_no_trail_k.png`,
  run `gasb-k-fix`: Arokh held at 289792 40000 262000 facing the shrine, two shots, frames every 0.1 s during both
  flights). The puffs showed only around the head in the held-dragon runs, which shoot along a heading the camera does not
  follow; the native fire ball was not visible in flight in the same runs either, so these harness views do not settle
  the trail. It was not looked at while flying freely.
* The poison ball (8033) was never seen. Its draw distance comes from its size (`shading & 0x10000` clear, journal
  2026-11-12/gfx-models.md) and its UVs lie between 1 and 2; setting `0x10000` did not show it (`gasb-k-s3`).
* Every converted sprite animation card in every level now has the disc layout; only the poison trail was run.
* A save that took the poison crystal with the earlier pack may keep the flame icon if the breath list (with the icon
  word) is restored from the save; not checked (the owner's current quicksave is on foot in Grimstone Mines).
* While the HUD switches to fire the orb's top looked cut flat in one frame (`hud_poison_fire_poison_after_fix.png`, middle);
  not looked into.

## Follow-up: the owner's Grimstone Mines save (breath carried from an older pack)

Report (real play after the 19:02 install): in "OotF 04 - Grimstone Mines" (`Slot33` quicksave of 17:21, poison taken in
Wartok Canyons with an older pack) the poison shot is heard but nothing is seen, and the HUD orb stays the flame with the
poison selected. Backup of that save before this work: `dist/DrakanPC/save-backups/manual/2026-11-28-gas-breath-real/`.
Runs used copies only (`build/review/gas-breath-real/card1721`); the owner kept playing and quicksaving during the work.

### What the save holds

Logged from the controlled dragon (`[dragon-breath]` lines, run `gbr-fly3`): count 2, entry 0 = weapon `0x302` (record
`0x3340a` "!! FireBall 3 !!") / alt `0x228` (`0x329e4`), icon 0; entry 1 = weapon `0xb86` (record `0x3477b`, RESOURES
18299 "Main Poison Breath") / alt -1, **icon 0**. A fresh take with the current pack in Wartok gives icon 4 (no fix line
in `gbr-final-wt`). The projectile class is the same RESOURES record in every level, so the save's poison fires the
current pack's projectile; only the icon word is stale.

### HUD icon (runtime, `drakan_dragon_breath.cpp` `fixBreathIcons`, commit 440fafc6)

Every PadMgr update with the controlled dragon, in Order of the Flame outside the arena, each breath entry's icon word
(`+8`) is set from its breath: the disc's five Dragon Power-ups by Weapon record (fire `0x3340a` 0, sonic `0x33850` 1, ice
`0x33524` 2, lightning `0x329ef` 3, darkness `0x32665` 4; by Alt. Weapon when there is no weapon), any other breath (the
converted poison) 4, as the converter. The word is written into the dragon's list, so the next save carries it. Log line
`breath 1 (weapon b86 / alt ffffffff): HUD icon 0 -> 4`.

### The gas puffs (formats `ootfmodel.ts`, `polygonTail`)

Free flight in open air (Wartok, the owner's pre-take save, crystal taken, one `place` to 289792 45000 262000 facing -z,
then no more placements): the fire ball is visible ahead of Arokh; the poison projectile flies (watch `8=31f61`) and its
puffs are spawned (factory probe: about 100 `0x34866` actors a second along the path, visible bit set, model 8086) but
nothing was drawn (`before_fix_poison_nothing_drawn_wartok.png`).

Bisected on copies of the installed pack (`build/review/gas-breath-real/mods-*`, runs `gbr-c-*`): a z thickness for the
card's OBB or vertices changed nothing; copying 5993's 0x0204 record, or only the **u16 between the polygon table and the
UVs** (2 on the disc card, 0 on the converted one), drew the green puff. On the disc that u16 is 0 on 525 models and the
polygon count on 233 of the 777 that have it; the engine draws a sprite card only when it is not 0. The converter now
keeps it when reading a PS2 model and writes the polygon count there for cards laid out by `discSpriteCard`. Pack
reconverted (`extras.py ootf ... --play dist/DrakanPC --force`, save build `493b53de681b8791` kept) and installed with
`Build-LocalGame.ps1 -Incremental -ModDirectory build/ootf/mods`.

Native comparison: the Sonic breath's own smoke (pointed at by the poison projectile, `gbr-c-s1`) also shows only near the
head; puffs released further along the path are not seen with either card, so the visible trail is the gas cloud at the
mouth that drifts and fades over about 0.6 s.

### Evidence (`build/review/gas-breath-real/`, installed exe and pack, the owner's settings)

* `control_fireball_inflight_wartok.png`, `control_fireball_full_frame.png`: the fire ball in flight (control).
* `poison_gas_puff_inflight_wartok.png`, `poison_inflight_full_frame.png`: the green gas cloud of the poison shot, fading
  over 0.5 s (the small white mark above is the aim reticle, in every frame).
* `hud_grimstone_fire_poison_fire_poison.png`, `hud_grimstone_poison_full_frame.png`: the owner's Grimstone save, mounted:
  amber, green after `wheel -1`, amber, green.

### Not verified / open

* **No shot was seen in Grimstone Mines itself.** Mounted at the mine entrance (167715 45633 252450) Arokh does not move,
  climb or breathe: the attack bit never sets, a `place` does not move him, the rider's `+0x94` is 1 (not the stale attack
  state) (`grimstone_mounted_arokh_frozen.png`, runs `gbr-fly*`, `gbr-to*`). The mounted state was reached with
  `live_drive.py approach` and quicksaved into a copy (`cardmounted`); the HUD evidence comes from that copy. Why he is
  frozen there, and where the owner heard the poison sound, was not found. The poison visuals were checked in Wartok
  Canyons, with the same RESOURES projectile.
* The poison ball (model 8033) is still not seen; giving it the polygon count after its polygons did not show it (run
  `gbr-c-b1`). The PC look is mostly the gas; the ball is 0.15 lu across.
* Puffs further along the path are not drawn (as with the native Sonic smoke); the PC draws the whole trail.
* The other converted sprite cards get the same value; only the poison trail was run.
* The icon rule was run for the poison only; the ice / lightning / darkness entries were not.
