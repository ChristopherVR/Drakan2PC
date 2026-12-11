# Disc regions: PAL SCES-500.06 and USA SCUS-971.28

The port was written against the PAL release. Since 2026-10-29 the builders also accept the USA release and build
it as an **experimental** version: the game recompiled from the USA executable with the IOP/sound/disc HLE and
keyboard / mouse / gamepad input, movie pacing/completion protection, stereo-option synchronization, and profile-driven
PC settings/pause integration, direct mouse look and keyboard strafe/walk (checked with combat and flight harnesses).
The [feature matrix](#feature-matrix) records the migration of PC features that depend on native addresses and
object layouts. [What is left](#what-is-left) tracks the remaining work. This page is
the source of truth for the player-facing summaries ([install guide](../guides/install.md#usa-disc-support-experimental),
`README.md`, the installer text). Investigation notes: [initial USA work](../journal/2026-10-29/usa-region.md), [profile migration](../journal/2026-10-30/disc-profiles.md).

Native Linux and AppImage builds accept either ISO. USA builds use the shared host input setup for their profile's
pad hooks and have separate work, play and AppImage data folders. USA Linux gameplay remains experimental.
The browser and Android preview builders accept both discs. The Order of the Flame converter targets the selected
disc. PAL campaign playback has been exercised and a full USA conversion and playthrough remain open.

| | PAL | USA |
| --- | --- | --- |
| Boot ELF (`SYSTEM.CNF BOOT2`) | `SCES_500.06`, 4,566,488 bytes, `VER=1.04`, `VMODE=PAL` | `SCUS_971.28`, 4,563,544 bytes, `VER=0.10`, `VMODE=NTSC` |
| ELF SHA-256 | `7d790b35…3b8e` | `252e82d1…040b` |
| Build stamp in the ELF | `May  3 2002 13:24:48` | `Dec 17 2001 17:42:38` (five months older) |
| Sony libraries | SDK 2.3.0 (`libmc 2.3.2`) | SDK 2.2.0 (`libcdvd 2.2.2`, `libmc 2.2.1`) |
| Memory card id | `BESCES-50006` (`…Slot1`, `…Settings`) | `BASCUS-97128` |
| IOP replacement image | `IOP\IOPRP23.IMG` | `IOP\IOP.IMG` (+ `IOP\VSSVER.SSC`) |
| Languages | `ENGLISH FRENCH GERMAN ITALIAN SPANISH` | `ENGLISH` only |
| Builder status | validated | experimental: plays by keyboard and mouse in Level 1A ([Feature matrix](#feature-matrix)) |

## Disc layout

Both discs hold the same tree under the language root (`COMMON`, `LEVELS`, `MUSIC`, `WORLDCON`, `DRAKAN2.RRC`,
`LEVELS.RRC`, `*.HSD`). On the USA disc every one of those files lies inside one 1.17 GB extent that the ISO9660
directory also lists as `DRAKAN2.BIN` (LBA 572); the per-file directory records point into it, so a path lookup
(`hle::IsoFs`, `RSRCIOP`'s `sceCdSearchFile`) finds the same names. Most sizes are equal; the NTSC movie/speech
containers differ (`LEVEL0RO.VDB` 213,672,854 → 217,233,918 bytes, `LEVEL0RO.SDB` 3,558,486 → 4,801,254,
`SYSTEM.SDB`, `.XDB`, `.TXD` by a few bytes; `LEVELS.RRC` 79,685 → 78,664; `OUT_SPTS.DEF` is PAL-only). The IOP
modules differ in size (`RSRCIOP.IRX` 36,652 → 31,100, `MCMAN.IRX`, `LIBSD.IRX`, `SDRDRV.IRX`), consistent with
the older SDK. `LIBSD.IRX` is still found at `IOP\MODULES\` (reverb presets).

## Executable differences

Same section list; `.text` grows by 0xe70 bytes (0x3d73f4 → 0x3d8264), `.data` shrinks by 0x1aa8, `.bss` grows by
0x1380. The VU1 microcode (`.vutext` and the six DVP overlays) is byte-identical, so the private
`ps2_vu1_image.inc` and the four VU1 AOT slices are shared; only the file offsets differ (`regions.json`
`vu_chunks`, +3696 bytes).

`analysis/scripts/region_map.py` matches the 12,173 PAL functions (`analysis/functions.csv`) against the USA image
by relocation-masked instruction patterns (jump targets, `lui` halves and non-`$sp` 16-bit immediates masked):

| Match kind | Functions | Meaning |
| --- | --- | --- |
| exact | 6,815 | whole normalised body found once |
| neighbour | 5,241 | short or repeated body, placed by the neighbouring functions' delta |
| callsite | 47 | the callee named by a `jal` at the same place in matched callers (body differs) |
| fuzzy | 41 | opcode-similar function inside the gap its neighbours leave (≥ 0.75 ratio) |
| unmatched | 29 | PAL-only code (jaw/speech animation, `FlankingAI`, "Load Settings", SDK 2.3 additions) |

3,860 matched functions are bit-identical, 7,078 differ only in absolute addresses, the rest also in immediates.
The USA build has its own extra code (`FlyingAI`, older `libcdvd` paths). All 171 jump tables in matched
functions sit at the mapped `jr` with the same target count.

### Structure layouts

The data-reference pairing also shows that **object layouts differ**, not just addresses. Inside matched bodies
2,407 loads/stores use an offset 4 lower in the USA build (179 distinct offsets between 0x94 and 0x1118, e.g. the
player object's `+0x1024` spell list is `+0x1020`, `+0xab0` → `+0xaac`), and 95 byte accesses 2 lower
(0x9d–0xf5). PAL added fields (the jaw/subtitle members in the string table are PAL-only). Every PC feature reads
such offsets (`runtime/gameui/include/gameui/Addresses.h`, `runtime/input/include/input/Config.h`, the
`drakan_*` hooks), so translating addresses alone is not enough to enable them.

## How a region is selected

| Step | Where | What |
| --- | --- | --- |
| Profiles | `scripts/buildtool/regions.json` | boot name, serial, memory-card id, ELF size/SHA-256, recompiler config, function/jump-table CSVs, VU offsets, status, runtime profile path |
| Disc check | `scripts/buildtool/prepare_iso.py` | reads `SYSTEM.CNF BOOT2`, picks the profile, verifies the ELF hash, writes `region` / `boot` / `serial` into `local-input.json`; the default template `configs/drakan.toml` is swapped for the region's (`configs/drakan-usa.toml`). `--detect` verifies the ELF before printing `pal` / `usa`. Incremental builds verify the supplied ISO again and refuse it if its region differs from the work directory. |
| Recompiler input | `configs/drakan-usa.toml`, `analysis/regions/usa/{functions,jumptables}.csv` | generated (below); PAL inputs unchanged |
| Runtime prep | `scripts/prepare_local_runtime.py` | accepts either verified ELF; VU image identical |
| Build | `Build-LocalGame.ps1` | reads `local-input.json`, passes `-DDRAKAN_GAME_REGION=<region>`, uses `<WorkDir>/<boot>`; a non-PAL build deploys to `dist/DrakanPC-<region>` so it never replaces the PAL play folder |
| Player build | `Build-Drakan.ps1` | always deploys to `dist/DrakanPC` (installer shortcuts); when the ISO is the other region than the existing `build/game`, that folder is rebuilt from scratch |
| CMake | `cmake/DiscProfile.cmake` | discovers profile IDs/boot names from the registry; validates and generates the selected runtime profile in the build directory; metadata changes trigger reconfiguration |
| Runtime | `ps2recomp/ps2xRuntime/src/lib/drakan_region.{h,cpp}` | `drakan_region::build()` profile (boot name, serial, save id, NTSC flag, feature capabilities, typed movie/audio/input-flow/settings layouts, language count); `guestAddress(palAddr)` = identity on PAL, table lookup elsewhere (0 = no verified equivalent) |
| Overrides | `drakan_overrides.cpp` | registers the game override under the build's boot name; `supports(Feature::...)` gates each subsystem independently |

PAL keeps the same recompiler configuration and feature set. Its address translation remains the identity path;
the shared movie hooks read PAL timing and layout values from its profile.

### Adding a disc and migrating features

1. Add its exact identity/hash, recompiler metadata paths and `runtime_profile` path to `regions.json`.
2. Add `configs/regions/<id>.json`: explicit capabilities, verified PAL-to-disc address pairs and typed layouts.
   An unknown address returns zero. Baseline and enabled migrated-feature requirements are checked during CMake
   configuration, before any hook can be installed. Unknown capabilities, missing mappings, zero addresses,
   conflicting input modes and invalid timing/layout bounds are rejected.
3. Generate its recompiler config from its function maps. Hand mappings and known absent SDK exports belong in
   that map directory's `config_overrides.json`, not in the Python implementation.
4. Build through `Build-LocalGame.ps1`. CMake discovers the new ID, boot filename, save prefix and capabilities
   without another region enum, preprocessor switch or per-disc C++ table. Tests exercise both current profiles and
   generating an additional synthetic profile without source changes.

This is the reusable path for **migrated** features, not an assertion that all PC features are portable already.
`generate_runtime_profile.py` explicitly blocks the remaining unported capabilities on non-reference ELFs. To migrate
one, replace its absolute accesses with verified translations, introduce typed class-specific offsets (never a global
USA `-4` adjustment), audit its callers and renderer dependencies, then define its required addresses and enable it
in each audited profile. Bow aiming and the Modern inventory and map still need guest layout audits.
Both input paths use the shared input module and direct camera hooks.

### Wrong disc or build

| Situation | What happens |
| --- | --- |
| `Build-LocalGame.ps1 -Incremental` on a WorkDir of the other region | `prepare_iso.py --refresh-config` stops: "holds a … build but the ISO is …; build the other region into a fresh WorkDir" |
| `Build-Drakan.ps1` / installer with the other disc than last time | `build/game` is deleted and rebuilt from scratch for the new disc; still deployed to `dist/DrakanPC` |
| `drakan.exe` started with the other release's disc image (`drakan.ini [general] iso`, `DRAKAN_ISO`) | rejects startup with "Drakan: wrong disc for this build" (verified in both directions) |
| Saves | the game writes its own id: PAL `mc0/BESCES-50006…`, USA `mc0/BASCUS-97128…`; neither release lists the other's saves |
| Play folders | `Build-LocalGame.ps1`: PAL `dist/DrakanPC`, USA `dist/DrakanPC-usa`; the installer always uses `dist/DrakanPC` |

### USA baseline (what a USA build installs)

`ps2_stubs::setIpuInitTables` (libipu tables 0x5163e0 / 0x516430), `LoadIopModules` (0x1016b0) and
`sceSifLoadModuleBuffer` (0x4c45e8) skipped (IOP modules are HLE'd), newlib `rand` (0x4cee98, `_impure_ptr`
0x51826c), `sceSdRemote` (0x4ba570; RPC buffer 0x56e6c0, end-function slot 0x516360), the RSRCIOP file/resource
services, SPU2 output, `DRAKAN_TRACE_FN`, and input: `installRegionInput` (`drakan_overrides.cpp`, selected by `BasicInput`) replaces
the libpad 2.2 entry points (`scePadInit` 0x4b0080, `PortOpen` 0x4b02e0, `Read` 0x4b0630, `GetState` 0x4b06b0,
`SetMainMode` 0x4b0bc8, `SetActDirect` 0x4b0c80) with the input module's pad sample, as the PAL glue does.
The native PadMgr frame hook publishes profile-driven screen/camera flow and runs the common pause policy.
`DirectMouseLook` installs the same camera-look and follow hooks on both releases, using profile addresses and
layouts. Direct and emulated-stick modes are available; unsupported profiles retain a sticky stick-mode fallback.
`MovementInput` supplies PadMgr, native callback and timer addresses for shared keyboard strafe/walk code.
The flag is independent of `AdvancedInput`; the basic backend calls only the migrated movement helper. The native
map is restored for physical left-stick control and mounted flight. Walk releases on menu/overlay ownership.
`DRAKAN_INPUT_SCRIPT`, autostart, shots, RAM dumps and scripted exit work through the existing harness.
`DirectCommands` delivers custom `ACT:` and `CMD:` bindings through the native keymap and callback. Quick Inventory
uses the current controller scheme's native pad binding so the guest scheduler can finish any work it starts.
Stereo-option synchronization uses translated sound/options objects and explicit field offsets.

### Runtime address table

`configs/regions/usa.json` lists the verified addresses used by enabled features; `scripts/tests/test_regions.py` checks each row
against `analysis/regions/usa/function_map.csv` / `data_map.csv`. PadMgr stick-map/mode fields derive from the paired object base at offsets `0x498` / `0x4d4`. Two rows come from reading both `sceSdRemote`
bodies (a "callsite" match, so its immediates are not paired automatically): the reply buffer
`lui 0x57; addiu -0x2100` → `-0x1940` and the end-function slot `lw 0x6f80(0x51…)` → `0x6360`.

### Hand-mapped SDK entries (`analysis/regions/usa/config_overrides.json`)

| PAL | USA | Evidence |
| --- | --- | --- |
| `sceDmaPause` 0x4b07b8 | 0x4aff10 | first of the two 28-byte functions after `sceDmaWatch` (libdma 2.2 has no D_ENABLEW write) |
| `sceSdTransToIOP` 0x4b9140 | 0x4ba4f0 | between `sceSdRemoteInit` and the `sceSdRemote` thunk; same argument packing and calls |
| `__sjpopnthrow` 0x4c4db0 | 0x4c5c20 | same offset inside the identical 0x1d8-byte gap after 0x4c5aa8 (24/24 words) |
| `__cp_exception_info` 0x4c7a98 | 0x4c8908 | +0x18 inside the matched 0x4c88f0 body |

Dropped (absent from SDK 2.2): `sceSifAllocSysMemory`, `sceSifUnloadModule`, `sceSifSearchModuleByName`,
`sceSifSearchModuleByAddress`.

## Regenerating the USA metadata

Needs both owned ELFs (extract with `prepare_iso.py --output-directory build/<dir>`), Ghidra as in
[ghidra.md](ghidra.md) with a separate project:

```sh
G=tools/ghidra/ghidra_12.1.4_PUBLIC/support/analyzeHeadless.bat
$G "$(cygpath -w tools/ghidra_proj_usa)" DrakanUSA -import <SCUS_971.28> -processor r5900:LE:32:default -overwrite -max-cpu 8
$G "$(cygpath -w tools/ghidra_proj_usa)" DrakanUSA -process SCUS_971.28 -noanalysis -scriptPath "$(cygpath -w analysis/ghidra_scripts)" \
   -postScript FixFunctions.java -postScript ExportFunctions.java "$(cygpath -w build/usa-ghidra)"
python -I analysis/scripts/region_map.py --pal <SCES_500.06> --region <SCUS_971.28> \
   --pal-functions analysis/functions.csv --region-functions build/usa-ghidra/functions.csv --out analysis/regions/usa
cp build/usa-ghidra/jumptables.csv analysis/regions/usa/jumptables.csv
python -I analysis/scripts/region_config.py --map analysis/regions/usa --pal-functions analysis/functions.csv \
   --template configs/drakan.toml --boot SCUS_971.28 --out configs/drakan-usa.toml
```

Ghidra found 12,128 USA functions (99.42 % of `.text`); `region_map.py` splits Ghidra functions so that every
matched PAL entry is also a USA entry (`functions.csv`). Regenerate `configs/drakan-usa.toml` whenever
`configs/drakan.toml` changes. A regression test compares the regenerated output to the committed config. The
translation tool reads hand-checked entries and `allowed_missing` from `config_overrides.json` beside the maps;
new missing exports cause an error before output is written. The same file lists the instruction patch sites verified
on USA. All eight stock water UV sites are 0x60 bytes earlier and contain identical original instructions, so both
disc configurations use the same signed texture-origin correction. The wide terrain chunk variant is enabled on both
discs. Its 42 patch sites had identical original instructions 0x60 bytes earlier on USA. The two other mod-dependent
variants still require runtime support on USA. There are no USA-specific mapping defaults in the tool.

## NTSC

The runtime's vblank clock is 60 Hz for both regions (the PAL port already runs at 60), and the GS output follows
the game's own `SMODE`/`DISPLAY` registers, so no mode switch is needed. Movie pacing is independent of the
vblank clock: PAL uses 25 fps and USA uses 30000/1001 fps. USA's logo/intro/outro have 316/3671/2515 frames versus
PAL's 264/3059/2098, consistent with the NTSC cadence. The movie-player frame counter and FPS-index offsets are
unchanged, but the screen manager has 32 slots on USA versus 33 on PAL. Both pacing and stale-listener protection
use these explicit profile values. Whole-movie audio/video sync still needs listening validation.

## PC settings and input flow

`InputFlow` and `OptionsSettings` are shared capabilities. Profiles supply the PadMgr and Options-handler
addresses, the active-screen/context/scripted-input globals, screen IDs and masks, the camera handle chain,
and the settings widget/text IDs. `generate_runtime_profile.py` rejects missing mappings or invalid layouts
before compiling. A future disc can use the same SDK input, F1 and Options integration by providing this
metadata; advanced camera, inventory and menu hooks remain separately gated.

The shared EE-frame pause policy requests native START, opens PC Settings once the native pause screen appears,
and suspends game controls while the overlay is open. Closing stays paused by default; `resume_on_close=1`
resumes only a pause initiated by that overlay request. A three-second fallback holds the EE if native pause
has not appeared during gameplay. Scripted input cancels pending opening/resume. Focus pause uses the same
frame boundary. Both releases combine the bounded camera chain with recent native look callbacks on foot or the
controlled dragon class while mounted. An active camera alone does not prove control during the opening walk. Flow never depends on the Auto Mount Dragon option.

The basic and advanced SDK input paths use the same host initialization for Win32, GLFW and the browser event
backend. Both use the same boot-time `skip_memcard_warning` option and Cross pulse, which stops when the game
requests the logo movie. Both discs passed native Linux quicksave, quickload, and a custom keyboard movement
binding. Browser gameplay and persistence checks continue below.

The basic input backend honors `DRAKAN_INPUT_INI`, polls once per native PadMgr update, releases the cursor
in interactive menus, and preserves profile camera addresses across settings reloads. PC Settings displays
the effective look mode and disables controls requiring unavailable profile features, including the Modern
inventory and map. Display/window,
audio and basic input controls remain usable. Unsupported game-command and quick-slot actions are omitted
from the binding editor without rewriting existing bindings. The editor offers numbered quick slots and known game
commands on both discs. The language selector follows the profile's language count.

The shared native Options code saves changes automatically on both discs and closes Options directly. The PC
overlay Apply/OK persists its own INI settings.

`TitleQuit` and `SavePages` share the native title Quit confirmation, keyboard and pad page navigation, and
the quicksave transaction. The profiles translate the active screen, focus routine and card/UI hooks. The four
native slot-name pointers are validated before the shared code changes their contents. The original executable
chooses each disc's save directory prefix.

## Feature matrix

Windows validation is current through 11 December 2026. See [Validation](#validation) and the
[11 December journal](../journal/2026-12-11/usa-memory-and-menus.md) for the paired runs.

| Feature | PAL | USA |
| --- | --- | --- |
| Build from the ISO, boot, memory-card screen, title, New Game, Level 1A | yes | ran |
| Keyboard in menus (arrows), Esc pause, WASD movement | yes | ran |
| Mouse look | direct (camera hooks) | direct yaw/pitch, persistence, idle stability and sensitivity reload measured by harness |
| Gamepad (XInput through the input module) | yes | both Windows builds accepted A from a virtual Xbox 360 controller at the title and started Surdana. Physical controller play remains open |
| Bindings from `drakan_input.ini` | yes | defaults, reconfigured quicksave/quickload keys, and custom `ACT:`/`CMD:` bindings tested on Windows; custom movement tested on Linux |
| Keyboard/mouse button prompts and HD native fonts | yes | Controller screen and both font atlases checked on Windows |
| F1 PC settings, Options > PC Settings, overlay input isolation | yes | harness passed; both close policies and preexisting-pause ownership checked |
| Native in-game key binding screen | yes | both Windows and native Linux builds changed and used a primary movement binding through Pause → Options → Gameplay Keys, then used it again after restart |
| Widescreen / FOV | yes | 16:9 and 100° FOV in Surdana, with native inventory crop exercised on Windows |
| Frame-rate options, PC frame pacing | yes | 30 FPS, 60 FPS, and uncapped gameplay measured on both Windows builds |
| Movie pacing / destroyed-screen completion guard | yes | implemented through the profile; see Validation |
| Skip boot logo / Escape to skip intro | yes | both paths passed on Windows, including Escape during active playback |
| Free mouse combat / camera follow | yes | shared code; native melee/target/block and flight steering checked |
| Keyboard strafing / native walk command | yes | profile-driven; movement and native walk press/release checked |
| Bow recovery after the last arrow | yes | both Windows builds fired the last arrow, cleared the attack state, and allowed Rynn to walk after another attack on an empty bow |
| Modern bow aim and first-person bow sight | yes | both Windows builds held the draw, fired on release and ran the first-person sight correction |
| Arokh target lock | yes | both Windows builds acquired the same Ravenshold target and cleared Arokh's target and camera lock after restoring a mounted quicksave |
| Dual wield | yes | both Windows builds equipped a dagger and scimitar through the native inventory, alternated striking hands, routed each blade's hit window and put the off-hand weapon away |
| Mouse on native menus and save pages | yes | clicked Load Game, page 2, Slot 5 and pause Options on Windows. Audio slider drag changed the native US volume. |
| Native option autosave and restart | yes | changed Master Volume with the mouse, returned to the title, and restored the volume in a fresh process |
| Native Controls typography | yes | Rynn and Arokh label widths and positions verified against the native canvas on Windows |
| Modern Tab inventory, full-screen Map and item strip | yes | paired Windows and native Linux runs equipped items, highlighted The Palace and returned to movement. Tab and Map also worked while riding Arokh. Windows covered summoning Ice Blast, staging and refunding a skill point and opening the Journal. [Paired replay](../journal/2026-12-11/modern-inventory-disc-parity.md) |
| Native title and pause Quit | yes | title Cancel and Yes passed, pause Yes follows `quit_exits` |
| Native save and load pages (16 slots by default) | yes | created and reloaded Slot 5, and wrapped between page 1 and the quicksave page with all eight manual pages enabled |
| Quicksave and quickload | yes | F5 wrote and replaced Slot 33, F8 restored it into gameplay on Windows |
| Native saving / loading | yes | created and loaded a native USA save in an isolated card |
| Modern title menu | yes | Continue loaded Slot 5 from page 2 on both Windows builds; the USA build opened the hosted native Options page |
| Modern pause, Save and Load | yes | matching health and objectives, page navigation, thumbnails, save creation, overwrite, in-game reload, and return to title verified on Windows |
| English intro and ending narration subtitles | yes | shared overlay; intro cue timing and native Show Subtitles toggle verified on Windows; live ending still to check |
| Gameplay dialogue text cleanup and scaling | yes | D3D11 native story lines at 1.00× and 1.40× |
| Mod voice clip subtitles | yes | both Windows builds displayed both pages of the same timed pack clip |
| Native subtitle test injection | yes | both Windows builds passed the synthetic text to the native subtitle setter |
| Memory-card warning auto-skip | yes | passed on Windows with an empty card and other automatic button input disabled |
| Sound | yes | HLE and stereo-option sync active, with non-silent 48 kHz output captured in Surdana on Windows |
| Independent Voice and Effects volume | yes | verified on Windows at 25% Voice and 50% Effects with the same soundtrack, effects and unaffected menu sounds |
| Positional sound diagnostics | yes | both Windows builds logged playback, listener-relative gain and final gain |
| View distance and far scenery | yes | both Windows builds matched fog scaling and widened Ravenshold's native scenery lists |
| Camera layer and terrain lookup | yes | matching alchemist replay and zero mismatches in over 65,000 verified native lookups on each disc |
| Native menu and loading typography | yes | both Windows builds used the decorative loading font at the paired native call sites |
| Native inventory typography diagnostics | yes | both Windows builds captured text, glyphs, and both font records from the native inventory |
| Native Equipment and inventory tabs by mouse | yes | both Windows builds selected and equipped the dagger, clicked the Spells tab, dismissed its help box, and returned to gameplay |
| Native Spells, Skills, Journal and shop mouse input | yes | both Windows builds selected Ice Blast and started its summon, spent and refunded an Archery point, kept the wheel inside the Journal page, and bought the same sword at the blacksmith |
| Native Map mouse input | yes | both Windows builds captured the Palace marker and returned to gameplay after a right-click on the Map |
| Numbered quick slots and controller quick bar | yes | both Windows and native Linux builds used numbered slots. Paired Windows, Linux, browser and Android runs selected an item with the right stick and committed it on release |
| Native 3D item-overlay depth clear | yes | shared hook and paired native draw calls; multipart bounds pass policy tests and still need a live widening check |
| HD textures | yes | D3D11 texture replacement logged during the same Surdana load on both Windows builds |
| Scene camera and ambient occlusion | yes | world, preview, and end-of-world camera events recorded; both SSAO and HBAO ran on Windows |
| Native per-vertex model lighting | yes | Ravenshold verification matched each disc's guest lighting for every sampled colour word |
| Extra model lights | yes | Catacombs replay folded additional lights into the same four native slots on both Windows builds |
| DLSS, scene models, ray tracing | yes | both Windows builds evaluated DLSS Super Resolution Quality and DXR using native terrain, water and models in Surdana. The optional DLSS 5 bridge is absent from the current source builds |
| Projected-polygon near clip and ground texture distance | yes | USA clip stress run passed; both builds changed the view scale to 0.8 at 1.25x in Surdana |
| Wide terrain chunks | yes | both Windows builds installed the 32-texture layout for stock Ravenshold and automatically selected it for a Surdana pack containing a 20-texture chunk |
| Ponytail cloth cadence and drag correction | yes | both Windows builds exercised the shared hook while Rynn walked in Surdana |
| Extended guest heap and terrain page pool | yes | both Windows builds crossed 32 MB and separately allocated native terrain pages from the pool |
| Level-load, save-write, save-restore and mount lifecycle | yes | paired Windows load and restore event order, quicksave lookup and mounted transition verified |
| Direct New Game level path | yes | both Windows builds started Ravenshold by its own name, then wrote and reloaded a native quicksave with a title confirmation and with automatic input |
| Host-triggered stock level transitions | yes | both Windows builds completed the same three on-foot exits and arrived mounted in Northern Tundra from Ravenshold |
| Native texture cache budget | yes | both Windows builds raised the native cache to 8 MiB and reported it at level load |
| Shadow distance, model and animation cache budgets, AI run cap | yes | live Surdana shadow and AI limits agree; resource budget hooks verified on both Windows builds |
| Native Linux / AppImage builds | yes | both AppImages reached the title and rejected the opposite ISO; both native play folders passed title quickload, in-game quicksave, and quickload back to Surdana |
| Browser builds | yes | both disc builds reached Surdana, saved in separate IndexedDB stores on the same origin, and restored the save after a page reload. A guest crash from an earlier USA replay remains under investigation |
| Android preview | yes | both ARM64 packages installed side by side, reached Surdana, and passed touch movement, pause, and manual save and reload after an app restart on the host Vulkan GPU |
| Wrong-disc guard | yes | both the builder and the deployed executable rejected the opposite ISO in each direction |

## Validation

2026-12-11 ([vertex lighting journal](../journal/2026-12-11/usa-vertex-lighting.md)): both Windows builds
ran the same Ravenshold replay with the native and guest lighting loops compared in game. Neither disc
reported a different colour word. Both builds also folded additional lights into the native model light set
during the Catacombs replay.

2026-12-11 ([view distance and menus journal](../journal/2026-12-11/usa-view-distance-and-menus.md)): both Windows
builds used the decorative loading font and matched fog scaling and far scenery in Ravenshold. The alchemist
replay exercised the camera-layer hook on region-native saves and verified terrain lookup against each
disc's original routine. Both builds also loaded Ravenshold directly from New Game and quicksaved and reloaded it
under its own name on separate native cards.

2026-12-11 ([lifecycle and sound journal](../journal/2026-12-11/usa-lifecycle-and-sound.md)): the standard Windows
builder deployed both discs. A fresh Surdana run per region wrote and reloaded Slot 33 twice, with paired
lifecycle events, the flat reference lookup, and isolated region-native cards. The shared texture-budget
hook honored the 8 MiB override on both builds. Both Ravenshold runs recorded the mount transition and exercised
the flight look-ahead hook. Both builds logged positional audio and displayed two timed pages from the same
subtitle mod fixture.

2026-12-10 ([native menus and saves journal](../journal/2026-12-10/usa-parity-native-menus.md)): the native title Quit
confirmation closes the USA and PAL play builds. Both write a native Surdana save in their own Slot 5 folder and
reload the save from page 2 after restarting. The USA quicksave smoke test wrote and overwrote Slot 33, restored
it with F8, and opened pause afterwards. A copied USA card also loaded from the title using a rebound key.
Both builds closed the playing New Game movie after Escape and generated keyboard prompts from their own disc.
Cancel in the title Quit box restores the title focus in both builds. The native pause Quit exits by default
and returns to the title with `quit_exits = 0`.

2026-12-10 ([widescreen reference](widescreen.md)): both discs selected a 16:9 projection in Surdana and used the
same base projection scales at 100° FOV. The frustum and native inventory crop use the translated call sites.
The Windows builder also retained the cached Visual Studio instance regardless of the CMake cache entry's type.

2026-12-11 ([platform verification journal](../journal/2026-12-11/usa-platform-verification.md)): the standard WSL
pipeline built two AppImages that reached the title and rejected each other's ISO. Both browser builds
reached Surdana and reloaded their own quicksave after a page reload. An earlier USA browser replay stopped
at a missing guest call target. The USA Android build reached Surdana with the host GPU and passed touch movement and
pause navigation after the software Vulkan attempt failed.

2026-12-10 ([input and build journal](../journal/2026-12-10/usa-parity-input-and-build.md)): the Windows USA build
deployed to `dist/DrakanPC-usa`. It skipped the memory-card warning and logo, reached the title with an empty card
and other automatic button input disabled, and exited cleanly. Both builds reached Surdana and logged terrain
draws with the configured 1.25x ground-texture distance before exiting cleanly. A USA run with a lowered clipping
threshold exercised over 9,000 clipped fans and reported no scratch violations or slot collisions. Both verified
discs were rejected when supplied to the other region's incremental build directory.

2026-10-30 ([combat/flight journal](../journal/2026-10-30/usa-combat-flight.md)): paired PAL/USA native-save
runs passed melee equip, target lock, target damage, block/release and survival checks. Movement runs passed
native walk press/release, movement, strafe without rotation, and the same -0.128 rad direct yaw with stable idle.
Native Ravenshold starts passed mounted identity, climb, forward movement, mouse yaw/pitch and primary/secondary
request release. Mounted F1/pause, overlay isolation, resume and preexisting-pause ownership passed on both discs.
No forced dragon state was used. These are feature checks, not bit-exact combat replays or proof
of breath damage, landing, dismounting, modern bow aim or dual wield. All source cards remained unchanged.


2026-10-30 ([direct mouse/settings harness journal](../journal/2026-10-30/usa-direct-mouse.md)): USA title
F1/Apply/close and native Options entry passed. Gameplay checks passed for native pause, neutral output while the
overlay owns input, both close policies and preserving an existing pause. PAL and USA direct-camera runs measured
0.128-radian yaw from 64 counts, 0.04 camera pitch from -36 counts (gain 1.8), stable idle pitch/yaw, and a
0.256-radian turn after applying double sensitivity through PC Settings. Runs use isolated INIs/cards, D3D11,
scripted input, RAM dumps and render-thread harness commands, without desktop automation. The subsequent
combat/flight checks below extend this coverage; alternate aiming modes still need broader gameplay coverage.

2026-10-30 ([profile journal](../journal/2026-10-30/disc-profiles.md)): all 153 Python tests and both C++ profile tests
passed. The USA native build was deployed through the standard builder. Two D3D11 runs from `dist/DrakanPC-usa`
exited cleanly: startup/title (45-second runtime limit) and New Game into Surdana (100 seconds, captures show both
pause and gameplay/HUD). Logs confirm the USA capability set and 29.970 fps movie pacing. These runs used isolated
test cards and silent SPU2 output; they do not establish whole-movie audio sync, listening quality or later-level
stability. PAL was covered by profile/policy tests, with no new native PAL play-test in this pass.

2026-10-29 ([journal](../journal/2026-10-29/usa-region.md)): the USA build compiles with no recompiler warnings, boots
from the USA ISO, shows the memory-card warning and the title screen, and with `DRAKAN_AUTOPRESS` loads New Game into
Level 1A Surdana. With `installRegionInput`, injected keys moved the title cursor (New Game → Credits with two Down
presses), Esc closed the pause menu, W walked Rynn forward and relative mouse motion turned the camera. The PAL build
was rebuilt incrementally after each step and a run from `dist/DrakanPC` still installed the full PC feature set and
reached the title.

## Full PAL and USA parity goal

**Status: open.** Full feature parity is the completion criterion. Keep working through the feature matrix
and record paired results for each target. A feature is complete when the same player workflow passes on
PAL and USA with the same settings and the standard build or installer.

The same supported build and install flows should accept either verified ISO. The ISO selects the executable
and profile automatically. The USA build should offer the same PC features and settings as PAL on every target
where PAL offers them, including the current Android preview. Each disc keeps its native save identity,
languages, original content and movie cadence. The runtime continues to require the disc matching its compiled ELF.

Reuse the shared build pipeline, filesystem, HLE, VU code and host features. The migration is primarily in
the features that read or modify guest state. The older USA executable has different function addresses and
object layouts, and the current feature matrix predates some PAL-only fixes. Maintain one implementation per
PC feature and describe verified executable differences in the profiles. Use the function and data maps
to find candidates, verify them against both executables, then add the required addresses and typed layouts
to the disc profiles. Grade each feature by the behavior observed on both discs. Keep unmapped hooks disabled
and have profile generation reject any missing dependencies for features that are enabled.

| Order | Work | Evidence required |
| --- | --- | --- |
| 1 | Establish the current Windows baseline and inventory the missing features. Audit `LEGACY_FEATURES`, `identityAddresses` gates, PAL address constants and renderer `sourcePc` checks, plus build and harness assumptions. Check PAL instruction patches and function variants separately because the USA config generator drops them. | Build and boot from each owned ISO using the standard builder. Record which current PAL features, fixes and defaults are present, disabled or unverified for USA. |
| 2 | Migrate menus, controller and keyboard bindings, save UI, inventory, map, quick slots, advanced combat and flight. Start with menus and saves, where `drakan_menus.cpp` already uses the profile's save ID. | Run equivalent traces on both discs with native saves and isolated test cards. Cover title and pause navigation, custom bindings, quicksave/quickload, save pages, inventory, map, combat and mounted flight. |
| 3 | Migrate runtime fixes, rendering and content integration. Include frame pacing, widescreen/FOV, scene hooks, subtitles, heap and engine limits, HD textures, supported DLSS paths, and shipped mod/campaign integration. Verify USA instruction patches individually where needed. | Compare the same scenes and settings on both discs, with equivalent audio/video and English subtitle timing on each disc. Check later campaign transitions, save reloads and a representative set of shipped fixes. |
| 4 | Migrate the multiplayer hooks and test fixtures, then verify the remaining build targets. The native Linux, AppImage, browser and Android builders accept USA. | Pass two-instance arena, co-op and PvP tests where supported. Compare Linux gameplay and saves and complete the remaining Android and browser checks before validating USA. |

Close the goal when every shipped PC feature has paired PAL/USA evidence on its supported targets, the stock
build and install paths work with either ISO without manual region selection, and the wrong-disc and save-isolation
checks pass. An environment blocker leaves the affected verification open. Update the feature matrix, installer
and player guides before marking USA support validated.

Remaining Windows checks include mounted breath cycling, target-lock loss, and later campaign progression.
Other platform checks include Linux controller and mounted combat replays, longer browser play and the guest crash,
and Android controller, combat and later gameplay. Use matching native cards for each edition.

Commit only public profile metadata, original port code and test sources. Keep ISO/ELF data, generated game code,
saves and captures local.

## What is left

Rough effort, per area, to bring a PC feature to USA (address translation through `guestAddress()` plus an audit of
every struct offset the feature reads against the -4/-2 shifts above):

| Area | Guest addresses used | Effort |
| --- | --- | --- |
| Boot/IOP/sound/IPU baseline | 9 | done |
| Keyboard / mouse / gamepad pad path | 7 | done |
| Movie pacing, movie-done crash guard | 3 + movie/screen layout | migrated to profiles |
| Options "PC Settings", F1, pause/input integration | handler + frame hook + explicit flow/settings layouts | done; harness checked |
| Native title Quit, save pages and quick save/load | 13 + native screen and slot layouts | migrated and exercised on Windows |
| Native menu mouse | widget and slider layouts with profiled globals and callbacks | migrated and exercised on Windows |
| Native option autosave and Controls typography | paired native options table, window hook and text functions | migrated and exercised on Windows |
| Native in-game key bindings | Pause Options input capture and persistent gameplay bindings | both Windows builds rebound Move Forward from W to H in game, moved about 117 native units with H and repeated the movement after restarting. Both native Linux builds also saved the new binding, moved Rynn with H, and used H after a complete restart. The shorter restart replays moved about 1,205 native units on PAL and 1,268 on USA before clean exits |
| Voice and Effects volume | paired sound-gain entry and identical instance and descriptor fields | migrated and exercised on Windows |
| Modern menus | GUI, options and rendering hooks | title, pause, manual Save / Load and inventory views exercised on Windows. A native walk into the Kragmor return exit opened the modern level-change Save screen on both discs, wrote the Kragmor and Surdana files and resumed play in Surdana. Both saves reloaded into Surdana in fresh processes |
| Direct mouse camera look/follow | 8 addresses + explicit camera layout | done; PAL/USA harness measured |
| Keyboard strafe/native walk | 3 addresses; shares camera stick-map layout | done; PAL/USA movement and flight checked |
| Mounted input and breath | player and item fields, native pitch correction | both Windows editions held 1.53 radians of downward mouse pitch while hovering and fired the stock fireball and flame stream in Ravenshold. Breath cycling with multiple learned types, damage, landing and portable mounted combat still need paired checks |
| Arokh target lock | collision filter, terrain visibility, native unlock and save lifecycle | [paired Windows Ravenshold acquisition and restore](../journal/2026-12-11/arokh-target-lock-disc-parity.md). Terrain and range loss, dismounting, portable replays and Rift encounters remain open |
| Widescreen / FOV | 9 paired functions and render/input globals | migrated on Windows |
| Frame rate | profile addresses, return sites, and player motion flags | all three world-rate settings exercised on Windows |
| Scene camera and GS phases | camera capture, paired render scope and stable GS phase IDs | migrated and exercised on Windows |
| DLSS scene models and object motion | resource managers, pose reader and per-object renderer call sites | both Windows builds replayed stable object motion and evaluated Super Resolution in Surdana. Other scenes and supported ray backends still need paired checks |

| Inventory / Tab screen and full-screen map (`gameui/Addresses.h`) | profile-backed drawing, native state, and equipment and spell fields | paired Windows and native Linux replays covered equipment, The Palace map marker, mounted Tab and Map, and the return to gameplay. Windows covered spell selection and summon, staged skill points and movement between primary and optional Journal records. Both Windows and native Linux editions scrolled past the first page, reached the final optional quest and returned to the top |
| Native parry observer | native attack start, update and damage hooks, player fields, HP setter return site | paired Windows runs entered the dagger parry window and correlated native incoming damage with actual HP loss |
| Dual wield | equipment selection, attachments and mirrored weapon motion | [Windows and native Linux equipment, enemy hits and off-hand quickload, plus browser hits and off-hand persistence across a page reload](../journal/2026-12-11/dual-wield-disc-parity.md). Android combat still needs paired checks |
| Multiplayer character assets | verified disc-derived previews and motion pack | [both discs produced all 15 previews and the same motion payloads](../journal/2026-12-11/multiplayer-character-assets-disc-parity.md) |
| Multiplayer replicas and local peer sessions | native actor creation, weapon attachments, controller lists, lifecycle and fixed-rate UDP | [Windows mirrors and same-disc peer sessions](../journal/2026-12-11/multiplayer-ghost-disc-parity.md) and [reciprocal roster animation](../journal/2026-12-11/multiplayer-coop-disc-parity.md) passed on both discs |
| Campaign co-op | peer sessions, native messages, level following and chest state | [paired Windows exit, chest loot, damage, late-join chest and door catch-up, nearby late-join chest loot, dedicated host migration, reciprocal roster animation and native title-to-Surdana sessions](../journal/2026-12-11/multiplayer-coop-disc-parity.md). Both native Linux hosts applied off-hand damage claims and both players exited cleanly. The Windows host opened the native Town Door and the stationary remote guest opened its matching copy after synchronization. The catch-up opened a different door |
| Multiplayer arenas and PvP | arena and PvP hooks, player and actor layouts | PAL and USA passed the full native Linux melee arena replay and the Windows title-to-arena replay. Both Windows editions landed native spell hits through the Multiplayer menu and both clients agreed on the 5–0 frag-limit result. The same USA session landed an arrow hit. Separate native Linux PAL replays landed arrow hits and credited a kill with the placed bow. [Ranged replays](../journal/2026-12-11/multiplayer-coop-disc-parity.md) |
| Narration subtitles | shared resource trigger and native option | intro verified on Windows; ending soundtrack compared, live ending still to check |
| Gameplay subtitle presentation | paired native draw entry, resume sites and text fields | migrated and exercised on Windows |
| Mod voice clip subtitles and subtitle test injection | speech buffer and lifecycle hooks | paired live pack cues verified; reset behavior covered by the subtitle contract tests |
| Level-load/save lifecycle and texture cache | native lifecycle entry points, texture manager and cache callback | migrated; campaign integration still needs audits |
| Order of the Flame pack | disc-bound templates, manifest target, level registration and save-layout baseline | Windows and native Linux passed the converted intro through Ruined Village and a campaign quicksave and restart on both discs. Both AppImages restored their matching native Linux campaign saves and accepted movement. Windows also passed direct starts in Volcanic and Rift World. The USA Volcanic replay picked up the first rune through live input, and the USA Android package opened the campaign picker. Earned transitions, the ending, browser playback and paired Android gameplay remain open. [Pack and playback checks](../journal/2026-12-11/ootf-pack-disc-parity.md) |
| Host-triggered level changes | exit and arrival hooks, actor and trigger records, transition return sites | stock on-foot and mounted routes verified on Windows, including walking after a mounted arrival in Crystal Mine |
| Browser/Linux USA build and play validation | — | paired Linux saves, a custom movement binding and quick-bar navigation, and paired browser New Game, saves and quick-bar navigation verified. Longer combat and later-level workflows remain open |

Widescreen uses the profile's verified camera chain and screen ID offset. The render, terrain-cell and viewport
hooks are paired, including the original return offsets in the world-end, first-frustum and inventory crop callers.
The scene-camera hooks translate guest entry points, globals, and the world-end call site. The renderer continues to use
the same phase IDs for both discs. The object-motion and scene-model readers still need an audit. Player-object offsets shift by
4 from about 0xa3c (e.g. `+0x1028` →
`+0x1024`, `+0x1030` → `+0x102c`, `+0x1040` → `+0x103c`), which affects the Tab/inventory and spell code.

`analysis/regions/usa/function_map.csv` maps 99.8 % of the PAL functions, so code addresses are mostly mechanical;
the struct-offset audit is the real work. Data addresses come from `data_map.csv` (3,198 PAL addresses with an
unconflicted USA pair) or, for addresses no matched body references, from reading the code.

### Multiplayer arena startup on USA

The region profiles now supply the arena hooks and the equipment and spell offsets they use. The Windows command-line
arena reaches the native level loader on both discs. The level filter retained 3,518 Surdana actors and 290 City of the
Damned actors on each disc. The retained City of the Damned actor stream matched byte for byte.

PAL opened the gameplay HUD and entered Surdana Meadow with the filter enabled. On USA, the same HUD (`0x11`)
initially stopped in the native font loader (`0x285a74`). The plain font cached a texture resource with a live
stream callback before the level loaded. After filtering, the HUD found that resource retired with its callback
slot cleared. Leaving the level unfiltered bypassed the failure. Disabling PvP and the font overrides and
increasing the HLE resource delay left the filtered failure reproducible.

The native font hook clears that expired cache entry before the original loader resolves the font. In the native Linux
USA two-peer replay `usa-linux-surdana-scoring`, players entered filtered Surdana Meadow at different spawns, received
their native starting weapons, and both saw a pickup removed and respawned after the server accepted the claim. A
native melee kill updated the score and the victim respawned. F5 and F8 were vetoed and both players quit cleanly.
The PAL replay reached a native melee kill and later stopped advancing during starting-power setup. The revised
spell upgrades run on the guest scheduler so a resource load can wait. With that change,
`{pal,usa}-linux-surdana-paired-final` each passed all 25 replay checks. On each disc, both peers reached ten rank-3
spells, had no creatures in their post-sweep dumps, recorded Alpha as the frag-limit winner at 1–0, and quit cleanly.

### Finding the multiplayer addresses for a new disc (2026-11-01)

`analysis/scripts/mp_region_find.py` lists the 79 hard-coded PAL addresses used by the arena / co-op / PvP / ghost /
level-change / lifecycle hooks (`inventory`) and finds signature-based candidates for another region's ELF (`find`,
then `table`). Only unique hits are reported; on the USA ELF 68 of 79 are unique and all 68 agree with `function_map.csv`
/ `data_map.csv`, 2 are ambiguous (`0x13b7c0`, `0x3d5a30`), 9 are range ends or scratch addresses that are not symbols.
The profile records the verified subset. The USA Windows build supports command-line peer sessions and campaign co-op.
In `{pal,usa}-win-native-versus`, both clients hosted or joined Surdana Meadow from the modern title, loaded the arena,
and spawned the other player's character. Both discs passed all 14 menu-to-match checks, including the lobby countdown.
Notes: [journal](../journal/2026-11-01/usa-multiplayer-addresses.md).
