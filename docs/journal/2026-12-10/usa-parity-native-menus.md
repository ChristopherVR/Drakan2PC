# PAL and USA native menus and saves

The USA title already contains the Quit row at the same widget ID as PAL. The shared hook enables that row and runs
the game's Yes/No box using the translated title handler, screen factory, focus routine and screen manager.
The load and save screens on both discs share the slot key handler, entry stride, selection and rescan offsets,
and the four 8-byte slot-name cells. The shared save code follows and validates the native name pointer table.
The title's Load Game row scans all manual pages and the reserved quicksave. F5 and F8 drive the existing
native save and load transaction from either PadMgr path.

| Verification | Evidence |
| --- | --- |
| Title Quit | No returned to the focused Quit row. Yes then shut down the host on both discs. |
| Pause Quit | On both discs the native confirmation shut down the host by default. With `quit_exits = 0` the same action returned to the title. |
| Save browser | Windows Save Game, PgDn, Page 2/4, slots 5 through 8, and an actual Surdana Slot 5 save on separate cards |
| Cold load | Each fresh process recognized its copied Slot 5 card, listed the numbered save with its preview, and restored control in Surdana |
| USA quicksave and quickload | Missing F8 was ignored. Held F5 wrote once, a later F5 replaced Slot 33, and gameplay F8 restored it. The native pause opened after loading. |
| USA rebound keys and title quickload | A fresh process loaded the copied Slot 33 with F7 from the title. F6 wrote it and F7 loaded it again in gameplay. |
| Quicksave listed after eight manual pages | Both builds opened on page 9 with a quicksave-only card, wrapped to page 1 and back using R1/L1, restored Slot 33, and restored the manual slot names. |
| Unit tests | Both disc profile binaries, input tests, save page policy and the save/load UI tests passed |
| New Game intro Escape | In both regions the pre-Escape screen 29 snapshot had a live movie job. The active-screen pointer cleared within about two seconds, with other automatic input disabled. |
| Controller prompts | Both discs passed 104 resource checks and 21 font checks each. The PC keys and mouse icons appeared on the Controller screen. Both fonts registered at 2048×2048 with 93 decorative and 157 plain glyphs replaced. |
| Widescreen | Both discs used 16:9 with 100° FOV in Surdana and the same gameplay projection values. The native inventory crop expanded, and closing it restored the same projection in gameplay. |
| Audio smoke test | Both restored Surdana, walked using the same recipe, opened the Windows audio device, and generated non-silent 48 kHz output. |

Private traces are in `build/harness/menu-region-audit`. Runs use the regular play folders, disposable card copies,
and `DRAKAN_GAME=d2` where a campaign pack is installed. The regional profile contains address metadata only.
The title art, RAM, thumbnails and card payloads remain local.

The original PAL exit check treated every Yes/No box transition to the title as a pause Quit. It therefore exited
on No in the title's Quit box. The shared check now requires a confirmation reached from the pause screen.

The full Windows CTest run passed 185 of 194 tests with six fixture-dependent skips. Two renderer cases timed out
under concurrent testing and both passed on a serial retry. The UDP smoke test failed its connection check in this
environment. The full Python suite also hit sandbox restrictions on sockets, junctions, subprocesses and local Git
operations. The focused disc-profile, ISO, Android-toolchain and Visual Studio tests passed.
