# Rift World giants and the floating Runeblade

The 20:21 Slot 33 quicksave (`FB338FCB08CC`) loaded through F8 with Rynn in the Rift World approach tunnel and
her Volcanic Runeblade equipped. The replay used a copy of the card and placed Rynn next to trigger 183 to skip
the tunnel walk. The trigger played the confrontation cinematic, `10.1a`, through to the return of gameplay.

The converted level uses the Primitive Giant model for original boss-head objects 108 through 111. The converter
places them at the altar floor and gives them `Wait For Trigger`. They stayed at their four spawn positions with
250 HP each. Their visibility flags changed and two were in the screenshot after `10.1a`, while Delon still had
650 HP. The original wake comes from timer 474 at the end of `10.2a`, after Delon's defeat.
[Original encounter logic](../2026-11-01/ootf-puzzles-ending.md#2-how-the-pc-game-ends)

The original and converted `10.1a` both show Runeblade prop 512 and then hide it and return it to its storage
coordinates at 36.08 seconds. After the scene, the prop (resource `0x34650`) was still at
`(341739, 100425, 186158)`, beside Rynn. Her equipped Runeblade was a separate resource, `0x346b4`, and was back
in her hand. The prop remained at the same position in both captures after control returned.

The replay log, images, and memory captures are in `build/harness/live-drive/rift-delon-trigger-20261205`. The
original quicksave, the copied quicksave, and the installed campaign pack retained their starting hashes.

## Fixed encounter

The converter imports the retail `drevil(h)` mesh, rig, textures, and clips for all four heads. It clears the placed
visibility flags and keeps timer 474 as the wake trigger. The PAL runtime holds the neck bases at their original
horizontal positions. The bases sit higher inside the pit so the idle pose can reach the converted arena floor.
The controller still sends its native death message to counter 162.

The confrontation scene attached prop 512 to Rynn's hand and omitted the corresponding detach. The attachment
overrode the storage transform. The converter now inserts the release on the mapped hand channel before the
original hide and storage keys. Delon's defeat scene already includes its own detach.

The final replay loaded a copy of the 20:21 quicksave through F8. Placement skipped part of the approach and set
up melee range. Rynn defeated Delon with her carried Runeblade and invincibility disabled. The prop was hidden in
storage when the confrontation returned control. All four heads stayed hidden throughout the fight and defeat
scene, then the wake timer exposed them. Synchronized memory captures confirmed four live heads at their arena
positions. A separate quicksave reload confirmed the four visible heads survived a round trip. The full second
fight remains unverified.

The installed pack keeps save build `493b53de681b8791` and revision 10. The original quicksave retained its hash.
Evidence is under `build/harness/live-drive/rift-delon-slot33-final` and
`build/harness/live-drive/rift-delon-heads-final-roundtrip`.
