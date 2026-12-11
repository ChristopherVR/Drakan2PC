# USA lifecycle, cache and audio hooks

The standard Windows builder rebuilt PAL and USA from their own ISOs. The local USA image matched the length and
CRC of the ISO member in `Drakan - The Ancients Gates (USA).zip` in Downloads. The builder verified the executable
hash against the disc registry.

## Save and level lifecycle

The native level loader, save writer, save reader, PadMgr update, mount-class lookup, kill-list flush and reference
release have matching calling conventions and guest object fields in both executables. The shared hooks translate
the guest entries and global addresses. The native quicksave lookup is byte-identical and its flat-table accessor
uses the same fields. The accelerated path compares the accessor against the selected disc's function address.

Both Windows builds started a new game, loaded Surdana, wrote Slot 33 twice and quickloaded it twice. Each restore
emitted BeforeSaveRestore, BeforeLevelLoad, AfterLevelLoad and AfterSaveRestore in order, with the nested level
loads marked as save restores. Each save logged more than 5,700 accelerated reference lookups. The runs used
isolated cards and produced only their own disc's native Slot 33. Both exited cleanly from D3D11.

Starting Ravenshold on each disc recorded the transition from Rynn to Arokh and exercised the translated
flight look-ahead ray. Both incremental build directories rejected the opposite ISO, and the deployed
executables rejected the opposite ISO at startup.

The native texture manager's virtual callback and live byte counters match across releases. With
`DRAKAN_TEX_CACHE_KB=8192`, both builds raised the cache from 7,340,032 to 8,388,608 bytes and logged hits from
the same level events. Campaign path rewriting, the experimental host-triggered exit, and campaign-specific
actor changes still have their own PAL layout dependencies.

## Audio

The subtitle injection diagnostic uses each disc's speech text buffer and the subtitle object at speech manager
`+0x160`. The native gain and text hooks for timed mod voice clips share the same descriptor fields. Level and
save restore events clear the active clip and its seen handles. CTest now builds the subtitle contract against
both generated profiles and checks the native Show Subtitles flag at each disc's actual address.
Windows function traces confirmed that the same diagnostic line reached the native subtitle setter on both discs.

An isolated mod added two synthetic timed pages to the same opening dialogue on both discs. Both builds started
the clip once and displayed the first page within 10 ms of the clip clock starting and the second at 600 ms.

The two positional sound diagnostic entry points use matching listener, instance and manager fields. With
`DRAKAN_SND_DBG=1` the runtime translates the listener pointer, world position, sound culling threshold and
engine context. The paired dialogue runs logged playback, listener-relative gain and final gain on both discs
and exited cleanly.

## Target coverage

WSL returned `E_ACCESSDENIED` and Docker denied access to the Linux engine pipe. ADB could not start its server.
The focused builder and profile tests passed 120 checks with three skips, and five focused CTest targets passed.
The broader Python run encountered host restrictions on socket binding, process control, directory junctions
and temporary Git remotes. The builder path check passed when rerun with a shorter temporary directory.
The [full parity goal](../../reference/regions.md#full-pal-and-usa-parity-goal) remains open.
