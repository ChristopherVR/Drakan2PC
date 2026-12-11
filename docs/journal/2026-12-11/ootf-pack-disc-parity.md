# Order of the Flame pack selection on PAL and USA

The installed pack started the intro and reached Ruined Village on PAL. The USA build refused that pack because
its manifest targets PAL. The standalone converter had been writing `target.profile = "pal"` even when the
builder supplied a USA ISO. The builder also reused the previous ISO's extracted template whenever the files
were present.

The builder caches the template, hosts and player data together for each ISO input. Extraction retains the
disc's `SYSTEM.CNF`. The converter uses that file and the selected ISO to resolve the manifest's target, and it
checks that they agree before reading level data. It uses the previous pack's save layout only for a compatible
disc target.

Both owned ISOs supplied a complete `LEVEL1NA` template. The two level files have different SHA-256 hashes.
The converter refused both crossed template and ISO combinations and proceeded to loading template data for
each matching pair. The builder suite exercised switching PAL to USA and back to PAL in the same work directory
and reused the original PAL extraction on return.

## Conversion and the first campaign save

The original English PC disc archive supplied all 23 levels. The converter produced 12,466 files for each
disc. The USA ISO has the stock level files but no `LEVELLST.TXT`. The first USA run loaded the pack files,
then refused to offer the campaign because none of its levels had registered. The file service now starts the
merged index from an empty list on a disc without one. It adds a level once it has resolved the corresponding
file. On PAL it retains the original index order and appends the pack levels.

Both Windows builds registered all 23 levels, played the converted intro through to Ruined Village and moved
Rynn 468 world units on PAL and 463 on USA. Both wrote their own Slot 33. A new process restored each save
from its separate campaign card and walked another 382 units on PAL and 379 on USA. Both reload replays quit
cleanly. The USA process that wrote Slot 33 stalled after the save completed, so a separate replay used the
resulting card. Its reload ran with `DRAKAN_MULTIPLAYER=0`. Later transitions and play on the portable builds
still need paired replays.

A second USA run restored that card, moved Rynn, wrote Slot 33 again, returned to play and exited cleanly.
That run used native Pause and Save menus and `DRAKAN_MULTIPLAYER=0`. The cause of the first run's stall
remains open.

The late-level harness opened Volcanic and Rift World directly from New Game on each disc. Both builds
confirmed the intended level in the native lifecycle log, accepted movement as Rynn in Volcanic and as
Arokh in Rift World, and exited cleanly. The harness bypassed the route into those two levels.

The native Linux builds also registered the converted levels, reached Ruined Village from a blank card,
and wrote their own Slot 33. Fresh processes restored those saves and accepted movement. All four runs
exited cleanly. They used the native Pause and Save menus under Xvfb with Mesa's software renderer.
The private evidence is in `{pal,usa}-parity-linux-ootf-{opening,restore}` under the Linux harness directory.

Both standard AppImages restored their disc's Ruined Village Slot 33 from the native Linux run and quit cleanly
after scripted movement. Actor positions moved 548 world units on PAL and 2,873 on USA. The replay supplied the
matching ISO and locally converted campaign through the launcher's environment variables. The package ran under
Xvfb using its extract-and-run path. The paired logs and memory snapshots are in
`{pal,usa}-parity-appimage-ootf-restore-iso` under the Linux harness directory.

In `pal-volcanic-earned-parity`, live input collected the Volcanic rune, opened its lock, took the key, opened the
cage and mounted Arokh. The replay fired native fire breath inside the sanctum. The designated target remained,
so the later route and ending were left open. The run saved its progress and quit cleanly.

The USA replay collected the same rune through live input in `usa-volcanic-earned-native-placement`. It stopped
advancing during the lock sequence, and the driver could no longer complete a scripted exit. The paired lock,
sanctum and later progression checks are still open.

`usa-volcanic-through-lock-no-autosave` reproduced the stall with the scheduled saves disabled. A noninvasive
debugger snapshot found the game thread in the native item-list draw routine after the rune pickup. The cause of
the stall remains open.

A separate mounted replay in stock Ravenshold reproduced a difference relevant to the sanctum shot. The USA
controller levelled to about 0.49 radians down after the mouse stopped. Both controller bodies have the same two
local rotation calls at the same offsets from their entry points. The runtime now uses the disc profile for those
calls, with suppression limited to the controlled dragon while the mouse owns a steep downward pitch. The
rebuilt Windows clients both held 1.53 radians at the last hover snapshot, saved to their own slot 33 and quit
cleanly. The local replays are `{pal,usa}-win-steep-pitch-{before,fixed}`.
