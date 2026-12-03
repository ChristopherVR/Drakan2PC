# Islands Night objectives

The Islands Night arrival timer (5553) enables the “Find Way to the Succubus Lair,” “Rescue Arokh,” and “Succ Lair Icon” records together. Both authored objectives used the enabled flag as completion. The icon has the same quest sound as those objectives, so the converter classified it as a journal entry and showed the shortened class name.

The built-in objective list puts finding the lair first and uses the saved completion flags for both tasks. The modern map reads the icon as a place captioned “Succubus Lair” on existing packs and saves. The screen regression test opens both objectives with all three markers enabled, checks the map and pause labels, and verifies that completing the first task advances the current objective to “Rescue Arokh.”

On the copied Islands Night quicksave, all three records were enabled and their completion flags were clear. The rebuilt game showed both objectives open on the map and pause menu, with “Succubus Lair” under Places. This pack supplies the icon as a journal-only record, so the Places row has a caption without a selectable map pin. The before and after captures are under `build/harness/islands-night-save-objectives-before` and `build/harness/islands-night-save-objectives-verified`.

## Completion events

The previous display fix still left finding the way open until its row disappeared on entering the lair. The lair's own arrival timer enabled “Get Arokh” and the objective table treated that as freeing him. Arokh is in the rune cage in Volcanic. Picking up the Rune Cage Key leaves him captive. The key-gated detector (1994) plays scene 9.6a, which resumes his actor updates. The native running flag was clear on arrival, with the key in inventory, and during the scene before his release. It was set when he was free and after quickloading the post-release save.

The map now carries the completed finding objective into the lair. Its arrival record preserves that result on return to Islands Night. Rescue Arokh remains open until the Volcanic release. The runtime reads Arokh through his link to Rynn and recognizes that Rynn has control when mounted.

The deployed build showed finding the way open in Islands Night and complete immediately after the native level transition. In Volcanic, the map showed Rescue Arokh open before and after picking up the key, complete after the release scene, and complete after a fresh launch and quickload. The runtime reader and objective list agreed at all five RAM checkpoints, including during the release scene before Arokh resumed his updates. Captures are under `build/harness/lair-objectives-entry-verified`, `build/harness/volcanic-rescue-objective-skip-opening`, and `build/harness/volcanic-rescue-reload-verified`. The separate Rune Cage Key objective still used its earlier marker rule in those captures.

## Discovery checkpoints

Quest records become visible at different points in the lair. Scene 8.0a enables the Magic Mirror marker through timer 3601. Scene 8.0b enables the Throne Room marker through timer 3603. Reaching the Throne Room can also enable that marker. The map and pause menu now use the recorded discovery before listing either objective. Named objectives in Wartok Canyons, Grimstone Mines, the Islands, Islands Night, and Volcanic also use their discovery records. A hidden objective's raw journal row stays out of the merged list.
