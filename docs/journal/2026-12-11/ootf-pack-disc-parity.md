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
