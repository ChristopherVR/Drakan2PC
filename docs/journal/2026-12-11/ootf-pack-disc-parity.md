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
and reused the original PAL extraction on return. Full USA conversion and campaign playback require the
original Order of the Flame PC install or disc image.
