# Modern inventory views on PAL and USA

The Modern inventory uses the disc profile for native draw hooks, shared screen and renderer pointers, stats,
quests, region names, and equipment and spell fields. The profile generator checks the addresses used by the
views before enabling them. The inventory, Pause and quicksave code share the already translated screen pointer.

Both Windows builds restored their own Surdana quicksave, opened Modern Tab, equipped Rynn's Dagger in the
right hand and Rusty Scimitar in the left, and displayed the correct slots, details and icons. They opened the
Spells page and dismissed the native help. A second paired replay unlocked spells via the native debug menu,
selected Ice Blast and displayed its name, skill requirement, damage and mana cost. Confirming Summon advanced the
native summon state to `1` on both discs. A paired Journal replay opened the Surdana objective, dismissed the
native help and returned to gameplay.

Both full-screen maps drew the current objective and highlighted The Palace when its row was clicked. The PAL
renderer uses a 512×512 native GUI frame and USA uses 640×448. Fitting the authored map and markers to those
frames along each axis keeps the same displayed proportions. At 1280×720 with a 4:3 game picture, the map
widths measured 702 and 705 pixels, respectively. The strip equip action changed the native weapon on both discs.

Holding Escape while dismissing Modern Tab had opened Pause after the inventory released input. Held buttons now
stay consumed until released. The paired replays closed Tab with Escape, Map with M and the strip with I, then
walked roughly 159 native units from the same Surdana checkpoint and exited cleanly. The input regression test
also covers a held controller Start. Inventory format strings resolve in all six menu languages.

Private Windows evidence is under `build/harness/*-modern-paired-final` and
`build/harness/*-modern-inventory-skills-survey`. Summon and Journal evidence is under
`build/harness/*-parity-summon-confirm` and `build/harness/*-parity-skill-points-confirm`. The logic and locale tests
also cover fitted map geometry, button ownership and localized templates.

In `build/harness/*-parity-skill-keyboard`, the working native Archery level went from 1 to 2 and back to 1 on
both discs. Unspent points went from 1 to 0 and back to 1. The committed level stayed at 1 through the replay.
In the paired Windows `*-parity-mounted` runs, both Tab and the full-screen Map opened in Ravenshold while Arokh
remained the controlled actor (`0x1001c`). Closing each view returned to mounted play, and both runs quit cleanly.

Both native Linux WebGPU builds restored their own quicksave, equipped the dagger and scimitar through Modern
Tab, selected The Palace in the full-screen Map, used the item strip and exited each view. Rynn moved after the
strip closed in both replays. The completed runs are under the Linux build checkout's
`build/harness/*-linux-modern-inventory-complete`. The initial software-renderer replays reached their deadline
during Tab. The longer deadline allowed both runs to finish. In `build/harness/*-linux-mounted-modern-inventory`,
both Linux replays recorded Arokh (`0x1001c`) as the controlled actor while Tab and Map were open in Ravenshold.
Both returned to flight and quit cleanly.

The Windows PAL Shadowmire save showed four primary and two optional quests. The wheel moved from the completed
Surdana objective to the last optional quest and back. In `{pal,usa}-win-journal-extended-native`, both editions
loaded seven displayed entries from matching quest tables seeded into copies of their own saves. The wheel selected
the completed primary entry and moved into the optional list. Both screens showed the same order and details and
returned to gameplay before clean exits. The original cards were kept separate from the fixtures.

The installed Android previews use the native inventory presentation. Both editions opened it with the touch
overlay, selected the Journal and Map, dismissed native help and returned to gameplay. The PAL replay used
Surdana and the USA replay used the converted Ruined Village.

A 20-record fixture exposed a stop at the final visible Journal row. Wheel and vertical controller input now follow
the full quest order, skipping section headings and bringing the selected row into view. The standalone regression
test crosses from the last visible primary quest into the optional list, reaches the end and returns to the first
quest. The rebuilt Windows clients did the same in `{pal,usa}-win-journal-scroll-fixed`. Both selected the same final
optional quest, returned to the first entry, closed the Journal and quit cleanly.

The rebuilt native Linux clients repeated the long-list replay in `{pal,usa}-linux-journal-scroll-fixed`. They
selected the same last optional quest as Windows, returned to the first entry, closed the Journal and quit cleanly.
