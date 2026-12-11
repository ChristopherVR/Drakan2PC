# Native dual wield on PAL and USA

The USA equipment slots start at player offset `0xa44`. Its left and right weapon holders are at
`0xe8c` and `0xeb0`, and its combo step is at `0xb18`. Each field is four bytes earlier than on PAL.
Both discs use the same inventory controller, weapon ownership and skeleton attachment layouts.
The profile validates the inventory details entry and the return sites reached by the skinning and
root-motion hooks.

The Windows replay used isolated native Surdana quicksaves. Both started with the bow drawn and
carried Rynn's Dagger and a Rusty Scimitar bought at the blacksmith for 255 gold. The replay
equipped the dagger in the native equipment screen, selected and equipped the scimitar, closed
the screen, attacked six times, then returned to the screen to unequip the scimitar.

| Check | PAL SCES-500.06 | USA SCUS-971.28 |
| --- | --- | --- |
| Inventory details | Showed “Equips to left hand”, then “In left hand” | Same |
| Equipment and attachment | Right hand held the dagger. Slot 2 and left-hand bone 19 held the scimitar, with Rynn as its owner | Same |
| Strikes | Three right and two left strikes entered the trace, with full pose mirroring on each left strike | Three right and three left strikes entered the trace, with full pose mirroring on each left strike |
| Blade windows | Four right-only and two left-only observations, with zero wrong-hand observations | Three right-only and three left-only observations, with zero wrong-hand observations |
| Unequip | Slot 2 and bone 19 were empty. The dagger remained equipped | Same |

The harness also checked the reflected grips and root motion within its existing tolerances.
Quicksave replays schedule holds by input sample so a renderer stall cannot collapse a press and
release into the same sample. Both generated disc profiles and the dual-wield harness tests passed.

Reproduce with `scripts/harness/dual_wield_check.py --region pal|usa --quicksave --save <mc0>
--exe <play-folder>/drakan.exe --cells 16,1`. The local Windows reports are under
`build/harness/pal-dual-wield-framed` and `build/harness/usa-dual-wield-framed`.
On both Windows builds, a follow-up replay quicksaved with the scimitar equipped, unequipped it through
the inventory, then quickloaded. The restored slot and left-hand bone held the scimitar again, and the
restored weapon owner matched Rynn. The local evidence is under `build/harness/pal-dual-wield-save-restore`
and `build/harness/usa-dual-wield-save-restore`.

In a separate Windows fight, the harness loaded paired native saves with Rynn placed beside the same
Surdana enemies. PAL recorded four left-hand and three right-hand hits. USA recorded one left-hand and
three right-hand hits. Both recorded zero hits from the wrong hand. The local reports are under
`build/harness/pal-dual-wield-hostile` and `build/harness/usa-dual-wield-hostile`.

## Native Linux combat and off-hand restore

Both native Linux builds equipped the dagger and scimitar through Modern Tab. The analyzer confirmed the
left attachment and owner, measured the mirrored grips and root motion, and found no wrong-hand blade
windows. The USA encounter landed two left-hand hits and one right-hand hit. PAL landed a left-hand hit
in the first encounter and a right-hand hit in a second run that approached with a short forward step.
Both PAL encounters used the same native save and enemy.

The save replay loaded an equipped quicksave, wrote it again on Linux, emptied slot 2 through Modern Tab
and quickloaded. On each disc the empty slot, attachment and owner read zero. After the reload, slot 2
again matched the left-hand attachment and the owner's registry reference matched Rynn. Both exited
cleanly. The private captures are in `*-linux-modern-dual-confirm`, `pal-linux-modern-dual-nearer`
and `*-linux-modern-offhand-confirm` under the native Linux harness directory.

The browser builds restored their own Surdana Slot 33 with a dagger and a scimitar. The test relocated copies of
those saves near the same hostile group and sent the same lock-on and attack inputs through the browser player.
The native combat trace recorded six left-hand and two right-hand hits on PAL, and three left-hand and two
right-hand hits on USA. Every logged contact matched the active strike. The PAL test copy omitted its receipt for
the optional multiplayer motion pack because that pack was inactive in the browser. The original save retained
its receipt. Android combat remains open in the [parity reference](../../reference/regions.md).

In isolated local browser profiles, both discs wrote a new quicksave with dual wield enabled and the dagger and
scimitar equipped. Reloading the page recovered the exact same save bytes from IndexedDB for each disc. After
Continue restored Surdana, a second quicksave still marked the same two weapon records equipped. The private
and original saves used separate profiles. The captured writes are `{pal,usa}-browser-dual-equipped-gameplay.rsg`
and `{pal,usa}-browser-persisted-reload-write.rsg` under the ignored harness folder.
