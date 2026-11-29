# Werokh’s Grotto cutscene and Arokh’s ice breath

## Werokh’s dialogue scene

Grotto detector 175 starts sequence `41`. Its Werokh actor controls Ice Dragon object 85 and has 18 animation actions for the body, neck, and jaw. The installed pack uses the Drakan 2 Ice Dragon 1 model (5146). Its converter tries to match clips by name, and the disc model has no matching clips for any of those 18 actions. The installed sequence keeps the three original position keys and drops every Werokh animation action. The first dialogue key places the model origin at y = 33,158 over terrain at y = 32,300.

A replay with the default model showed Werokh using a flight pose at ground level during dialogue, with his lower body cut off at the floor in the low camera shot. A second private pack changed only the Ice Dragon model selection. Its sequence retained all 18 animation actions and used the same position keys. In the matched shots, the original rig moved its head and jaw and used its authored ground pose. That comparison covers the first two Werokh dialogue shots. It does not test a retargeted version of the disc model or a full encounter on the original rig.

Captures are under `build/ootf-run/werokh-baseline/run/` and `build/ootf-run/werokh-source-model/run/`. The decoded sequence records are under `build/review/werokh/`.

## Arokh’s Ice attacks

Two replays from a copy of the Grotto quicksave in Slot33 opened mounted with Ice selected. Each mouse button spawned and advanced a projectile. Left click visibly drew a bright curling trail. Right click spawned the alternate's smaller, slower projectile, with no clear shot or trail in the sampled tunnel frames.

| Input | Order of the Flame | Installed conversion |
| --- | --- | --- |
| Left click | `Main Ice Weapon` (3031), PC ice projectile engine 42, IceShot mesh and Freeze Ring smoke | Drakan 2 `!! Ice Burst !!` (13604), weapon projectile engine 8, with the disc projectile and effect set |
| Right click | `Alternative Ice Weapon` (3747), weapon projectile engine 8, Ice Shard plus two follower projectiles and an Ice Fallout Trail | `Alternative Ice Weapon` (18244), weapon projectile engine 8, converted Ice Shard model 8040, empty Special Effect list |

`BREATH_STAND_INS` supplies the left-click projectile because the PC engine 42 has no equivalent in the converter. The installed right-click record has lost both followers and the fallout trail. The PC follower and trail engines (122 and 107) are listed as unsupported effect references. The projectile's movement is visible in the entity watch. A second replay higher in the gorge captured a shard burst at impact. The captures do not isolate whether the converted shard mesh itself draws in flight. Damage against a target was not tested.

The captures and logs are in `build/review/werokh/ice-click-1/`, `ice-click-2/`, and `ice-air/`. All test runs used private memory cards. The original-rig comparison used a separate mod pack.

## Fix

The default campaign keeps Werokh's original rig. All 18 animation actions reach the converted scene. The pack's save revision upgrades object 85 from the disc Ice Dragon class to the original-rig class after checking that their engine and parameter schema match. The campaign keeps save build `493b53de681b8791`. A replay of a save made before the fight on revision 7 logged the reclassification on load, played the dialogue with Werokh grounded, and showed him take off at the end. The captures are in `build/review/werokh/migrated-scene/`.

The Ice primary uses the PS2 travelling projectile handler with the original IceShot mesh, freeze-ring smoke, and projectile settings. The alternate uses the disc copy of the original Ice Shard mesh, its two follower projectiles, and the Ice Fallout Trail. Each follower keeps the original spread settings for all three axes. The conversion uses the disc copies of the three shared ice meshes, including the shard's strip draw list. Campaign power-ups keep the Ice HUD icon and the runtime updates Arokh's previously acquired Ice attack to the restored primary. The arena host still supplies the primary Ice attack in multiplayer maps.

The final pack has save revision 8. A staged play-folder run loaded a copy of the post-fight Grotto quicksave, replaced its Ice Burst entry with the converted primary, and kept the Ice orb through a quicksave and reload. Left click drew the IceShot in flight. Right click drew the central shard and both followers with visible trails. Captures and the projectile watch are in `build/review/werokh/verified-ice-final/`. All 869 formats tests and the two targeted runtime tests passed.
