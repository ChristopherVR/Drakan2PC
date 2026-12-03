# Death Mage ghosts in the Succubus Lair quicksave

Order of the Flame Slot 33 loads Rynn near `(106633, 216443, 161071)`. It restores the three Death Mages from
Succubus Lair objects 2127, 2128 and 2129 at 75 HP each. In a separate run, Rynn moved within view of one ghost.
The screenshots show it fading out and reappearing during the encounter, including a visible `longspell` cast.
The original and converted class both specify a maximum fade alpha of 0.2. The fix keeps that setting.

The PC class lacks the PS2 template's `Invulnerable?` property. The converter now sets it to zero for Death Mage
clones. A test pack with that property cleared still restored the active ghosts with bit `0x40000000` set in
their NPC flags. One ghost stayed at 75 HP through 35 attack inputs. After a successful Succubus Lair save
restore, the PAL runtime now clears the saved bit when the current class property permits damage.

The regenerated campaign kept the save build and revision. The installed pack used its three corrected Death
Mage records and retained the previous pack's other entries. The original quicksave was used through copied
memory cards and kept its SHA-256 hash.

The installed PAL replay loaded all three ghosts at 75 HP with their immunity bits clear. The harness placed
Rynn beside the encounter and protected her health while driving melee input. One ghost fell to −1 HP. F5
and F8 then restored the other two live ghosts. The combat trace and RAM captures are in
`build/harness/live-drive/ootf-lair-ghosts-installed`. A second replay with normal player damage captured the
ghost reappearing and casting in `build/harness/ootf-lair-ghosts-installed-visual`.
