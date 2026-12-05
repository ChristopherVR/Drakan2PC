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
