# Succubus Lair mirror scene and guide star

## Cinematic model

The December 4 Order of the Flame quicksave in Slot 33 loaded Rynn at approximately (106364, 222054, 179658). Walking via (101250, 178800) and (101250, 173050) onto the upper walkway triggered the post-Mirror scene 8.0b. The walk used keyboard movement and camera input through the game harness on a copy of the card. The trace is in `build/harness/live-drive/succubus-slot33-bridge-path`.

A second replay started inside detector 3214 to sample the scene. In the mirror close-up, two hand-like shapes are visible on the left of the screen as the Succubus raises her arm. The replay and brightened close-ups are in `build/harness/succubus-slot33-scene`. The geometry or rigging source of the extra shape is unresolved.

## Guide star

The guide star hovers near the first waypoint after control returns and stays there when Rynn passes the next trigger. Its position in the installed run varied around (106922, 223411, 170120). Sequence `ALC1` (source 196, installed 43) begins when detector 3214 starts the mirror scene. Its roughly three-second loop remains active when Rynn walks from X 105446 to 111683, past detector 3223 at X 108544. Stomp Player 3222 uses order 2 on PS2. It ignores advance messages while the current sequence runs. The PC player stops the current sequence and plays the next one.

A local resource override cleared bit 0 of the installed `ALC1` flags (0x15 to 0x14). The second run used the same copied save and post-scene movement. Sequence 43 ended, and crossing detector 3223 started `ALC2` (source 204, installed 44), sending the star toward its second waypoint. The rest of the route and a fix that preserves the intended hover loops remain unverified. The comparison replay is in `build/harness/succubus-slot33-guide-once`.

The original quicksave kept its SHA-256 hash, beginning `EF32D10EBCB9`.

## Fix and installed replay

The authored hands inherited mixed wrist, forearm, and wing weights. Nearby arm vertices also followed the wing. The corrected model binds each hand to its wrist and gives the affected arm vertices weights along the shoulder, elbow, and wrist chain. Other vertices still use transferred weights. The installed replay shows one hand on each arm during the mirror close-up. See `build/harness/succubus-model-verified/closeups.jpg`.

The PAL Stomp Player now stops the guide's prior sequence when it receives an advance in Succubus Lair. The native player still starts the next sequence, and the hover animations still loop until Rynn reaches the next trigger. The installed trace recorded all seven guide sequences in order, from ALC1 through ALC hide. The guide moved from the mirror walkway through the later waypoints and disappeared at its authored endpoint below the Throne Room approach.

The harness loaded the latest Slot 33 quicksave through F8, walked onto the mirror trigger, and followed the route through the green-lit corridor and into the Throne Room at roughly (238610, 221486, 153861). It used invulnerability and three checkpoint placements across the cleft corridor, the ledge after the breakaway floor, and the upper lift landing. The full trace, object positions, and final capture are in `build/harness/live-drive/succubus-throne-verified`. The original quicksave retained its SHA-256 hash. The installed pack changed only the four Succubus model records.

The PAL executable built and ran, the formats typecheck passed, and all 18 authored-model and Stomp Player tests passed.
