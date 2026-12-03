# Rift Crystal final chamber quicksave review

The 09:41 Order of the Flame quicksave in Slot 33 (`B1066A060828`) loaded through F8 with Rynn in the final Rift Crystal chamber at `(204838, 208722, 127667)`. The pressure plate (224) was already depressed. The real crystal (415) was present in the registry, hidden and absent from inventory. The review used private cards and the installed executable and level pack. The original save and graphics INI matched their starting hashes.

## The combination lock loses two inputs in conversion

The PC class for object 337 defines three messages. Switch 304 sends On to toggle A, switch 305 sends Off to toggle B, and timer 338 sends Lock to evaluate the combination when the plate sinks. The relevant placed objects, links and message values are all present in the installed level. The converter substitutes a PS2 Message Relay for object 337 and sets its incoming and outgoing messages to On. Off and Lock cannot affect that relay.

In a diagnostic replay, player placement provided access to switch 304. A single normal Use press changed the downstream counter (298) from 1 to 0 and showed the real crystal before any further switch or plate input. The switch also raised the pressure plate through its direct link. Walking onto the raised plate made it sink 100 units and started timer 379. The route from the chamber entrance to the switch is unverified.

## Reload hides the revealed crystal

After the single-switch reveal, F5 and F8 on the private card hid the real crystal again, with toggler 2253 still reporting state 1. The save contained state 2 for a second toggler, 2254, which targets the real crystal alone. The PC level has both togglers. The port restores both saved states against their linked objects.

In a copy of that post-reveal save, clearing only toggler 2254's saved state from 2 to 0 kept the real crystal visible after F8. Rynn walked up and picked it up with Use. The crystal entered inventory and its pickup timer disabled the exit energy barrier. This control isolates the saved hide state on 2254 as the cause of the crystal disappearing on reload.

Another copy of the original quicksave needed no state edit. After the left-switch reveal, Rynn walked up and picked up the crystal with Use before pressing F5. Inventory still contained it after F8. This replay used player placement beside the switch and near the pedestal before each interaction.

The retail comparison used the original PC level and class data. The proof runs, copied cards, object comparisons and RAM reads are under `build/ootf-quicksave-trigger-review` and `build/harness/ootf-trigger-*`.

## Runtime fix

The original lock cycles the left dial through three positions and the right through two. The plate timer sends a separate message to evaluate the selection. The lock broadcasts one to six On messages in one update, and the countdown that ends at zero picks the outcome. The PAL runtime now handles those messages on the converted relay and retains the existing counter, timer, trap and pickup links. The game saves the dial positions and release state in the chamber's unlinked native counter 296.

Both switches use the original repeatable mode. Their game interaction points stay on the walkable side while the switch models rotate, so the native Use action can reach them in either position. On load, the crystal swap restores the real crystal and its decoy to opposite states. The one-time initialization hider can no longer override that swap. Old saves restore the starting dial combination when they lack dial data. A recorded release or a crystal already in inventory keeps its progress.

The rebuilt game loaded a copy of the original Slot 33. The first left-switch press kept the crystal hidden, and F5/F8 retained that dial change. A second left-switch press followed by the plate left the crystal locked. The right switch and the next plate press released it. It stayed visible through F5/F8 before collection, and Use picked it up. Another F5/F8 retained it in inventory. The replay used placement to reach the switches and the pedestal, then used normal controls to activate the switches and to walk onto the pressure plate. A separately copied legacy save with the crystal already released restored it in reach. The Slot 1 wall restore still ran for all five wall groups. The original Slot 33 and graphics INI hashes matched after testing.

## Follow-up from the 10:39 quicksave

Slot 33 (`E87D865FD00E`) places Rynn on the already depressed chamber plate, facing the crystal. Both dials are at their starting positions. Follow the left passage around and up to the balcony lever, use it twice, and return to the central plate. After the trap passes, follow the right passage up to the other lever, use it once, and return to the central plate. The shield drops and Use takes the crystal. The map objective now mentions the two balcony levers and the central plate.

Tilting up slightly from the saved position at 90° FOV reproduced the dark band in 16:9. It appeared in the raster color before post-processing and with water, ray effects and the VU accelerators disabled. The depth and triangle capture located two bad triangles. Their packed horizontal coordinates span more than 2048 native pixels, over four times the world clip window. An off-screen vertex wraps in the GS's 12.4 coordinate field and pulls the terrain across the chamber. The shared GS core now rejects these triangles before they reach the raster and ray passes. The 90° widescreen sweep on the rebuilt executable showed the floor and plate at the same angles. The original save kept its SHA-256 hash.

The route replay used movement, jumping and Use from Slot 33, with private quicksaves between stages. Both left lever presses registered, the first return to the plate left the crystal locked, and the right lever rearmed the plate. Rynn returned by the right ramp, stepped onto the plate and picked up the crystal with Use. The inventory dump confirmed the pickup. The camera sweep and shortened map objective also passed on the installed executable. The replay files are under `build/harness/live-drive/ootf-final-walk-*` and `build/harness/ootf-final-installed`.
