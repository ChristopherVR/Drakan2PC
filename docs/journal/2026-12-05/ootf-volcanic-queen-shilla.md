# Queen Shilla and lava at the Volcanic bridge

Slot 33 loaded `OotF 11 - Volcanic` through F8 with Rynn on the bridge at approximately `(274302, 160443, 410783)`. The quicksave from 08:22 has SHA-256 prefix `D8852F78D6C4`. All replays used private copies. The original save and its pack record retained their starting hashes.

## Queen Shilla

The first replay held still for 30 seconds. A second replay moved Rynn along the bridge and sampled 58 seconds of gameplay. Shilla came within 3,297 world units of Rynn. Her only observed clips were Hover or Glide (`0x31c25`) and Fly Back (`0x31c26`). She stayed at 300 HP and Rynn stayed at 97 HP. The replay produced no observed attack, landing, or melee opening.

The original level places Shilla as a Queen (engine class 101, object 960). Her class defines `Start Butt Attack`, `Butt Attack`, `End Butt Attack`, and `Belly Attack`. The port uses an Armor Gryphon clone (engine class 30). Its schema lacks those four fields. Both records have an empty `Weapon Objects` list and a zero `Physical Attack` clip. The original PC guide describes a drop attack and recommends shooting her with the Energy Bow. The saved inventory has Magic Arrows and no bow. Bow damage and a recurring grounded phase remain unverified on this quicksave. [PC walkthrough](https://cdn.nivoli.com/the-spoiler/ACTION/Surreal/drakan.1.html)

The installed level also contains a placed Rune Cage Key (object 2785). With test placement on a copied card, Rynn picked it up through normal input and freed Arokh at his cage. The test skipped the walk to the key and cage and left the boss fight unresolved.

### Fight fix

The PAL runtime gives the Volcanic Queen a dive and recovery cycle after the native AI targets Rynn on the upper bridge. Shilla picks an impact point ahead of Rynn on the deck, commits to the dive, and stays grounded for 4.8 seconds before taking off. The native physical hit check applies her existing attack damage. The grounded window suppresses the gryphon's immediate takeoff reaction to a hit. The stock death handler receives the lethal blow.

The rebuilt play folder loaded a copy of the original Slot 33. Shilla's first dive took Rynn from 97 to 77 HP. Two dodges avoided subsequent hits. Normal swings with Mourn Bringer defeated Shilla on her third landing, after two takeoffs. The death handler placed a Rune Cage Key at the defeat site. The trace and captures are in `build/harness/live-drive/queen-fight-runtime3-melee`.

A separate replay saved after the first melee hit. F8 restored Shilla at 270 HP, and she took flight and landed again. The trace is in `build/harness/live-drive/queen-fight-runtime3-reload`. The installed executable changed and the original quicksave and campaign pack retained their hashes.

## Arena rendering and lava

The bridge view has jagged black wedges and sharp red seams where the lava meets the rock. They are visible in the stock replay and in a replay with modern water, ray reflections, and ray shadows disabled. The cause of the seams remains unconfirmed.

The source arena lava uses texture 46 on floor layers such as 937, 1700, and 1109. Its PC liquid material scrolls two textures at `+0.2` and `−0.2` level units per second. The installed level uses Proc Textures entry `0x486a` with material 55 for those layers. The converter chooses an animated liquid material only for type 2 water layers. The floor layers stay type 0, so they draw an ordinary terrain texture. The lava pattern stayed in place during both fixed-camera replays as the lighting changed.

The screenshots, RAM captures, and input logs are in `build/harness/live-drive/queen-shilla-slot33-stock`, `queen-shilla-slot33-approach`, `queen-shilla-slot33-native-water`, and `queen-shilla-slot33-key-check`.

### Forward walk and lava flow

A later Slot 33 copy (`4C70DCEDAF67`) started at `(275849, 160443, 417821)` after Shilla's defeat. Walking forward reached `(275830, 160502, 428004)`. The jagged lava margins appeared with modern water and ray effects both enabled and disabled. A raster depth capture from the bridge matched the dark wedges to rock faces. Several adjoining painted cells, including pairs on layers 934 and 849 and on layers 1114 and 1686, shared the same triangle plane and competed for depth.

Two disposable packs offset the lava geometry by 80 world units in opposite directions. Lowering it exposed dark rectangular patches in several lava bands. Raising it filled thin breaks while the bridge outline stayed visible. The runtime applies the priority change in raster depth and scrolls the lava tile at one repeat per five seconds. The flow applies to the converted terrain tile before texture replacement. The play pack keeps the original collision, layer heights, and save revision.

The installed Direct3D 11 build repeated the bridge walk with the player's water and ray settings. In a fixed-camera replay, the lava pattern moved about 10 pixels in 350 ms in two patches. A nearby reference patch showed no shift. The final forward replay also loaded the newer Slot 33 (`13D3F353516A`), which was further into Volcanic at `(268595, 140269, 208909)`. Rynn walked through the passage past the near pillars. The live save and graphics settings retained their hashes.

### Spellcast and grounded charge

The PC animation bank names the Queen's attacks `spellattack`, `buttcrush_spin`, `buttcrush_drop`, `buttcrush_bounce`, and `bellycharge`. The converted bank carries all five clips. The source class has an empty weapon list, so the port uses a PAL Orc Fireball with the original cast animation. The launcher uses native projectile motion and collision. Shilla pauses after impact, turns toward Rynn, moves along the bridge, and winds up a belly charge while she can still take melee damage.

On the earlier Slot 33 copy the installed build generated three moving fireballs. Rynn lost 6 HP during the second spell, before the next dive. She took 20 HP from the first dive and dodged the other two. Shilla pursued Rynn along the bridge while grounded and died to Mourn Bringer swings after the third landing. The trace is in `build/harness/live-drive/queen-fight-final`. The runtime suite passed 187 tests and skipped six data-dependent cases.
