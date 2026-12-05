# Runeblade crystals: the particle trail drew nothing

User report: "Rynn's Runeblade is not having the crystals it's supposed to have." Evidence and probes are private under
`build/review-runeblade/` (dumps, renders, class readers, `drive.py`) and `build/ootf-run/play-runeblade/` (a copy of
`dist/DrakanPC` without `textures/`, a copy of the Slot 33 card, and the runs). Nothing from either game is quoted here.

## What was compared

* **Model.** The PC Runeblade (Resources class 3171) draws model 3761 "Heron Sword" (one texture, 5370). The converted
  model is RESOURES.MOD 7839, texture 8221. Positions, polygon count and every UV match the PC dump. The PS2 V
  coordinate runs bottom-up against a texture stored upside down, so the two flips cancel. Flat renders of both OBJs
  are the same (`build/review-runeblade/r_compare.png`). Shading is 0x0a (smooth, shiny) as on the PC. A private pack
  with shading 2 drew the blade the same way, so the shiny bit is not the cause. The texture has one blue gem, at the
  pommel, and the copper rings. Both draw in game: the pommel gem is visible, and the gold runes show when the blade
  faces the light (`runs/runeblade-swing/sw8_crop.png`). No stand-in model and no scale change are involved.
* **Other drawings.** Rift World prop 512 and the Volcanic pickup are the same two converted classes (18000, 18100),
  with model 7839 and Special Effect 18003. The static "runeblade" scenery class (RiftWorld 245) draws PC model 3695
  "Stormbringer" on the PC as well; it converts faithfully.
* **Glow.** The PC class's Special Effect is "RuneBlade Glow" (6034, engine 83, particle trail). It has 400 particles
  a second, additive blue (0x3355f7), size 25, and its model is FX 3765 "sparkle01" (a sprite card, six textures). The
  converted 18003 kept those values. Its template is the disc's "Frost Sword" (a model and an empty `Textures` list).
  The model became the converted sparkle01 (7810) and `Textures` stayed empty.

## Root cause

PAL draws a particle trail's sprites from the class `Textures` list. Every disc trail a weapon glows with (the
enchantment glows such as "Iron/G Great Sword Glow", "Godfist : Glow") is model-less with one texture. With an empty
list, the trail spawns particles that have no sprite. The Volcanic bridge `Ice Effect` showed the same thing
([2026-12-05](../2026-12-05/ootf-volcanic-invisible-bridge.md), repaired there in the runtime with a native sprite).

The experiments ran on private packs, with the save loaded by F8, Arokh landed and the Runeblade equipped from the
inventory:

| Pack | Runeblade in hand |
| --- | --- |
| as installed | dark blade, no particles, idle or swinging |
| Special Effect set to the disc's "Iron/G Great Sword Glow" | green sparkles along the whole blade |
| 18003 with `Textures` = the first sparkle01 texture | blue sparkles on the guard, blade ridge and grip |

The PC data puts no other crystal on the sword, and nothing inserts the Rift Crystal into it.

## Fix (formats)

`particleTrailTextures` (`ootfclass.ts`) and a step in the pipeline's texture block fill an empty `Textures` list of
every engine 83 clone. The list holds the converted textures of the PC model, the texture carrier, as the Arrow Fire
step already does for its flame texture. In the full campaign conversion, all 25 converted trails now name textures.
These are the Runeblade and Atimar glows, the weapon power glows, Ice Sword, FrostAxe Snow, Freeze Arrow FX, Ice
Effect, Moving Particles and goblin sparklies. The save build is unchanged (`493b53de681b8791`, no class or object ids
added).

## In game (private pack from the fix, private copy of Slot 33)

`runs/runeblade-fix/before_after_idle_side.png` (left: installed pack, right: the fix). The blue glow now clings to the
cross guard, the ridge of the blade and the grip, and it follows every swing (`runs/runeblade-fix/sheet.png`). The
blade itself stays dark steel in Rift World's light, as the model and texture match the PC.

## Not verified

* No PC capture was available, so the density and spread of the glow are compared only with the PC field values.
* Prop 512 in scenes 10.1a / 10.2a, and the other 24 trails that now draw, were not filmed. That includes the
  Volcanic bridge `Ice Effect`: it now has the PC sprite, so the runtime's white fallback no longer applies.
