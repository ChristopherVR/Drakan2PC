# Order of the Flame crystal cast and icons

Fire, Ice and Lightning Crystal previews use new 192×192 RGBA artwork in the Modern Inventory and the quick inventory
strip. The converter renders the gem facets and metal mounts with antialiased edges. The crystal heads have distinct
shapes and elemental colors. The Fire Crystal and its `FIRE!` level alias share one image.

The Fire quick-slot replay showed Rynn playing the native potion clip on the upper-body layer. The original game data
for the PS2 staff raise supplied a standing motion with both hands above Rynn's head and close together. The converter
uses the raise and samples it back to the starting pose, with a hold across activation. It appends the result to
SYSTEM.ADB after the scene clips and records the resulting ID in `gameplay/crystals.ini`. The PAL runtime selects it when
the use action has attached a listed crystal. It keeps the clip going through item detachment and preserves the native
2.7-second use clock, charge consumption and the existing effect and caster protection paths.

Verified in the installed PAL build using private Rift Crystal quicksave copies. The Fire quick slot used one charge
(10 to 9). The Ice and Lightning inventory actions also used one charge each (9 to 8 and 4 to 3). Each selected the
overhead clip, spawned its effect once and left Rynn at 100 HP. The newer quicksave also cast Lightning from its existing
quick slot and kept Rynn at 43 HP. The Invulnerability Potion used its charge and played `DrinkPotion`. Screenshots
confirmed the new images at 3840×2160 and the Fire and Ice overhead poses during activation.

## Lightning icon and overhead grip follow-up

The Lightning Crystal's held model has a silver pointed frame and a violet inset. The icon follows that shape, including
the two side points. The Fire and Ice icon files compare byte for byte with the previous pack.

The first overhead clip brought Rynn's left hand near the handle with her fingers extended. Its pose also put the grip
beyond her left arm's reach. The revised clip stops slightly later in the lift, where the arm can still reach with a bend
at the elbow. The converter solves the left arm against the weapon frame and curls the fingers from Rynn's native
two-handed grip. The off hand closes around the shaft below the right hand. The same short handle is used by all three
crystal models.

The installed revision 10 pack replaced only the Lightning icon and the cast's key data. A new replay of the 43 HP
Rift Crystal save showed the corrected grip and inventory icon. Lightning cast once and Rynn stayed at 43 HP.

The Lightning icon and the held model now point up. In the earlier clip's overhead pose, the weapon's tip axis was
almost horizontal even though Rynn's hands were above her head. The revised shared clip turns her right wrist as she
raises the crystal and solves the left hand against the rotated handle. A replay shows both hands closed around the
upright Lightning Crystal during the hold. Lightning cast once and Rynn stayed at 43 HP.
