# Open issue review

## Ambient occlusion on grazing surfaces

The HLSL and WGSL passes fit a plane in reciprocal depth, where a planar surface is linear across the screen.
The fit uses a four-pixel baseline on a continuous surface and a one-sided fit at depth discontinuities.
The shaders retain the world-space depth bias, scale the maximum sampling radius with the target and
concentrate samples near contact edges.

The original D3D11 shader darkened the quantized flat plane in the new 3× test. The updated D3D11 and
WebGPU/Vulkan shaders kept the plane evenly lit and still darkened the wall-floor junction. The two
full synthetic suites also passed. [Issue #42](https://github.com/ChristopherVR/Drakan2PC/issues/42)

The deployed D3D11 build also ran both modes at 1536×1536 in the furnished Surdana room with
ray-traced shadows and reflections disabled. Compared with two captures with AO off, the modes
changed a few pixels around the bed and furniture, but the visible effect remained faint in that view.
The captures are under `build/harness/issue42-fancy-bed-ao-only`.

The follow-up captured depth and color directly at the AO draw. For the 1536×1536 target, the old
conversion put the camera center at (−4992, −4992) and shrank both focal lengths by 16. The camera
packet already supplies pixel units. Only GS XYOFFSET needs division by 16. Correcting this gives
the room view a center of (768, 768) and focal lengths of (576, 1097.14). On the same room view,
the corrected pass shades the contacts at the bed, ceiling beams, and doorway. Color captured before
and after the same draw shows that the effect comes from AO. The camera fixtures now use the same
units as the game. Reverting the mapping alone fails the depth-step and grazing-scene checks.
Captures are under `build/issue42-raw` and `build/issue42-raw-calibrated`.

## Off-hand weapon after teleport

The pose update now checks for a vacant left-hand bone when a melee weapon is still equipped in slot 2.
The equip hook and pose update use the same native attachment call and owner-reference handling.
Recovery leaves a drawn bow and occupied bones alone.

The deployed PAL build passed the bow draw, shots, return to dual wielding and alternating melee strikes.
A separate replay equipped both weapons in Surdana and used the native exit to Shadowmire.
In both levels slot 2 matched the left-hand attachment and its owner reference matched Rynn's model.
The particular teleport and save from the report remain unverified. The captures are under
`build/harness/issue41-bow-replay` and `build/harness/issue41-level-change`.
[Issue #41](https://github.com/ChristopherVR/Drakan2PC/issues/41)

An instrumented replay ran the native detach routine once with both weapons equipped, leaving the
off-hand slot untouched. With recovery disabled, the weapon stayed equipped in slot 2 and the bone
stayed empty through movement. With recovery enabled, the next pose update restored the same handle
to the bone. The owner reference still matched Rynn's model. Both runs exited cleanly. Captures are
under `build/harness/issue41-native-detach-{baseline,repair}`.

## Arokh at the snowy gate

The gate in the report matches Shiverbane's Dragon Eye Gate (4786). The PAL level data places
Maulgak in Shiverbane and links two mounted detectors (4198 and 7046) to gate sequence 1052.
The original walkthrough describes releasing Arokh near this gate after the Maulgak fight.
[Issue #40](https://github.com/ChristopherVR/Drakan2PC/issues/40),
[original walkthrough](https://gamefaqs.gamespot.com/ps2/451207-drakan-the-ancients-gates/faqs/15889)

Two staged D3D11 approaches at 70 FPS sampled the mounted actor and the active sequence count.
Arokh remained in place while a sequence was running. The lower approach had released him by the
14-second snapshot and the higher approach by the 20-second snapshot. Both accepted a subsequent
forward input and reached the gateway. A pre-pickup save is still needed to replay the reported
quest state and distinguish an interrupted sequence from the control pause observed here.
The replays are under `build/harness/issue40-shiverbane-flight{,-low}`.

A follow-up flew into the area from outside the arena. The higher detector sends Load (23), which
prepares the sequence without starting its clock. The lower detector sends Play Next (4). In the
high approach the sequence stayed at time zero with flags `0x6000` for more than 30 seconds.
Arokh still responded to strafe and forward input while those flags were set. A separate
approach continued forward into the lower volume, where the same sequence began advancing.
Time zero in the upper volume therefore identifies a preloaded sequence. The reporter's
loss of control still needs a save from before the approach. The captures are under
`build/harness/issue40-native-flight-replay`, `issue40-high-gate-hold`, and `issue40-stomp-probe`.

A fresh memory card run started on mounted Arokh in Shiverbane and approached the Dragon Eye
Gate from outside the arena on D3D11 at 70 FPS. The high approach loaded sequence 1052 at time
zero with flags `0x6000`. Arokh responded to lateral input, then a second forward pass reached
the lower volume. The sequence advanced to 4.90 seconds and finished, and a final forward press
reached the native exit handler. A separate high approach attempted to land and dismount, but
Arokh stayed mounted and could still fly past the gate. A lower placement in the arena let Rynn
land and dismount, and moving her to the arena detector started Maulgak's intro. The intro clock
advanced past 34 seconds while Maulgak remained offstage, so the run did not reach the state
after the fight and reward pickup. Captures and guest snapshots are under
`build/harness/issue40-fresh-flight-route`, `issue40-arena-replay`, and `issue40-boss-fight`.

Another fresh run dismounted in the arena, walked Rynn to the gate and called Arokh. He landed
nearby and Rynn could still walk. The remount attempt left Rynn on foot, so this checked the
summon and approach portions of the workaround. Captures and guest snapshots are under
`build/harness/issue40-foot-gate` and `issue40-remount-gate`.
[Save and route request](https://github.com/ChristopherVR/Drakan2PC/issues/40#issuecomment-7466065171)

The level-start override produced a mounted quicksave containing Shiverbane actors and a Surdana
level path. The native Surdana exit to Shiverbane generated a correctly named checkpoint at the
Dragon Eye Gate. That checkpoint loaded on foot and accepted movement. For the mounted replay,
the level path from the checkpoint replaced the path in a private copy of the mounted quicksave.
All other save records stayed unchanged. The game loaded the copy with Arokh controlled at
`655000 124020 568850`, then wrote its own Shiverbane quicksave. A fresh process loaded that
quicksave and repeated the gate approach. The gate sequence advanced, relinquished control and
allowed forward flight again. These saves represent a staged gate approach before Maulgak's
reward pickup. Runs are under `build/harness/issue40-checkpoint-gate-reload`,
`issue40-mounted-shiverbane-replay` and `issue40-native-save-full`.

## Surdana alchemist shop

The current PAL build replayed the candle-niche stair seam at 37 FPS on Direct3D 11. Rynn drew and
sheathed, jumped and continued moving uphill. The preceding Vulkan replay also remained playable.
The screenshots and guest snapshots are under `build/harness/issue37-dec07-d3d11`.
The report's save, its Russian mod and the old branch build are still needed to compare the exact failure.
[Issue #37](https://github.com/ChristopherVR/Drakan2PC/issues/37),
[previous Vulkan replay](../2026-12-06/surdana-bed-awning-recheck.md)

A separate 37 FPS D3D11 run used a new memory card and started outside the alchemist's shop.
Rynn crossed the doorway in both directions with weapon changes and jumped at the floor seam.
The screenshots show her body and the floor, and she traveled another 955 guest units after
the jump. The installed `drakan-character-motion` 1.0.0 was active. Captures and guest snapshots
are under `build/harness/issue37-fresh-game-route`.
[Save and mod request](https://github.com/ChristopherVR/Drakan2PC/issues/37#issuecomment-7466064890)

## Linux installation

The Linux guide now leads with the builder ZIP and native bootstrap for x86-64 Linux.
The v0.1.75 release includes the builder ZIP and the Windows installer. The native bootstrap passed
shell syntax and command-line help checks on Ubuntu 22.04 under WSL.

The native Linux bootstrap accepts `--appimage` and packages the compiled player directly from the
build output. It uses a checksum-pinned packaging tool and replaces the previous image after
packaging succeeds. AppRun remembers the external ISO and keeps settings, saves and mods in XDG user data.
The launcher keeps the payload available while the game restarts from the settings menu.
[Issue #39](https://github.com/ChristopherVR/Drakan2PC/issues/39),
[Linux installation guide](../../guides/linux.md)

A private x86-64 AppImage prototype was built from a previous native Linux deployment. Under
Ubuntu 22.04 in WSL it opened an ISO supplied outside the image, reached Surdana from a new card
and exited through the input harness. Configuration and card directories were created in the
external data directory. A separate run quicksaved to that card. Restarting the image loaded
the save back into gameplay and left the save file's hash intact. The new packager repeated the
save and reload checks with the current native Linux build. It wrote a new Surdana quicksave in
extraction mode, then loaded it through FUSE with the remembered ISO and preserved the save's
hash. A Vulkan run changed the world frame rate in PC Settings and used Restart now. AppRun
started a second game process inside the same extracted image. The image depends on the host
libraries of the native build, including the Ubuntu 22.04 FFmpeg libraries. The Windows build
under Wine is still open. The private prototypes and logs are under
`build/issue39-appimage`.
[AppImage packaging documentation](https://docs.appimage.org/packaging-guide/manual.html)

## Android preview

The local builder cross-compiled and signed an ARM64 APK. An Android 15 emulator installed it,
imported the matching PAL ISO through the document picker, displayed the title and entered the
opening playable scene. Android audio started successfully. A quicksave returned to gameplay,
and a fresh native process loaded the save from the title screen. Logs and captures are under
`build/android-emulator`. Physical device performance and controller compatibility are still
unverified. The release builder ships the Android build scripts and the guide.
[Android build guide](../../guides/android.md)
