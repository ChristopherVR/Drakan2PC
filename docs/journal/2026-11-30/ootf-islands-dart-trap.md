# Invisible darts in the Islands cave

Backtracking from the 07:15 Islands quicksave leads to the stone corridor between the cave and detector 2643. The eight
`Small Dart Hole` generators were active on the copied save. Four RAM samples showed `trap dart_d` and `trap dart_audio`
instances travelling along the corridor, with as many as 18 in flight at once. The shots played their sounds and the
corridor captures showed no darts.

Both projectile classes use engine class 8 and share converted model 8010 in `RESOURES.MOD`. The pack contained the mesh
but omitted its `0x0211` strip display list. The disc's engine-class-8 Trog Dart model carries this list.
`ootfpropdraw.ts` requests it for the Order of the Flame trap dart variants through the existing rigid model conversion.

The regenerated pack updated model 8010's `0x0203` vertex record and added `0x0211`. The installed update retains
save build `493b53de681b8791`, revision 8, and all other pack entries. A D3D11 replay used a private copy of Slot 33
and placed Rynn in the corridor. The before and after captures show the same wall emitters, with darts in flight only
after the update. The current quicksave kept its SHA-256 through installation. Captures and RAM samples are under
`build/islands-trap/`. All 871 formats tests passed.
