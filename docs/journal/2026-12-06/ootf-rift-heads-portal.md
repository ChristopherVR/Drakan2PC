# Rift World heads anchored on the rift portal

The user's 06:00 Slot 33 quicksave showed the four Rift World boss heads as small serpents that floated in the
chamber. In the original level, they rise out of the rift portal at the bottom of the chamber.

## Original placement

The PC level places heads 108 to 111 at height 58321 with no object scale. The Inner Rift and Outer Rift portal
objects, 457 and 458, sit at `(342016, ~57600, 182314)`. The PC terrain at the ring has the chamber floor (layer 73)
at 45000, an in-between layer at 63276, and the altar ceiling (layer 138) at about 95000 under the altar floor
(layer 140) at 98500. The heads, the portal, and Arokh after Delon's defeat cinematic share the chamber, layer 73.

The converted skinned head uses 2048 world units per model unit, the same as the PC. In the idle pose, the head
joint is about 19000 units above the neck base. With the authored transform, the heads reach about 77000, inside
the chamber and well below its ceiling.

## Why earlier sessions moved the heads

The first fixed encounter treated the altar slab as the arena. The runtime raised the neck bases so that the idle
pose reached the altar floor. The heads then poked through the slab, and their bases were outside every cell.
The next change shrank the heads to scale 0.27 so that they fit on the altar layer at 100500. The last change
moved them down to 83000 in the chamber but kept the reduced scale. The model scale, the PS2 template class,
and cell filing did not require either change. Both were side effects of the wrong arena height.

## Fix

The converter (`ootfpuzzle.ts` `bossHeads`) now keeps the authored position and leaves the object unscaled. The
PAL runtime (`drakan_rift_boss.cpp`) anchors the bases at 58320.53 with scale 1. When a save is restored, it
moves heads from earlier packs, which saved them at height 83000 and scale 0.27, onto the portal at full size.
The native move refiles them, and all four report cell 73. The regenerated pack changed only the Rift World
level. It keeps save build `493b53de681b8791` and save revision 10.

The Rift lock fallback in `drakan_input_glue.cpp` is still needed. A test build without it ran the native
search with the bases on Arokh's layer. The search usually found nothing, even with a head filling the screen,
and it twice picked a head behind the ring. The fallback and the old-save cell repair remain.

## Verification

The tests used a private copy of `dist/DrakanPC` without `textures/` in `build/ootf-run/play-rift-heads`. The
copy kept the user's `drakan.ini`. The harness set a 960 x 540 window and DLSS off. The quicksave was copied and
loaded with F8. Runs `run1` and `final2` are under `runs/`. RAM dumps showed all four heads at their anchors,
at height 58321, with scale 1.0, in cell 73, and with 250 HP.

* `runs/run1/overview_south.png` and `runs/run1/overview_east.png` show three full-size heads rising from the
  glowing portal around Arokh.
* `runs/final2/head1_hit.png` looks down into the portal while the necks rise out of it and Arokh's breath hits
  a head.
* In `final2`, normal flight from the quicksave spot entered layer 73, and F locked a head. From three facing
  positions, F locked the intended head. Breath attacks reduced two heads from 250 to 230 HP. The third
  locked head took 16 breaths and did not lose health.
* The heads used breath attacks against Arokh, which hit him in the screenshots. In `run1`, without the god
  option, Arokh lost health, and the game later returned to the quicksave position. That suggests he died.
  The other runs used `DRAKAN_PLAYTEST_GOD=1`.

The lock screenshots do not show the reticle clearly because the camera was still settling after placement.
The lock state comes from Arokh's lock flag and target ref in RAM. These runs did not cover the wake cinematic
or the full ending. The original quicksave kept SHA-256
`4E7D3D2CC859D74FE26F07C0B8003F37357F615B4333BE0A28ED0F324CBAEFAF` before and after the tests.
