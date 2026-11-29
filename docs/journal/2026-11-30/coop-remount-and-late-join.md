# Native co-op remount and late joins

Two PAL game processes used separate memory cards over localhost UDP. In `coop-native-cycle-a`, both started mounted
in the converted Wartok Canyons. After placing the host at a landing spot, the recipe used native controller and
movement inputs. The host logged `1->2`, `2->1`, then `1->2`. The guest logged one dragon spawn, then `parked` and
`re-mounted` for that player. The harness now has `--require-remount` to require all three events. Timing and approach
matter in the ground fixture, so a run can complete the dismount without making contact for the remount.
`coop-native-cycle-live-r2` repeated the full cycle on v14 with native Cross and movement inputs. The test read the
parked local dragon's position to set up the approach. The guest again parked and remounted the same dragon.

`coop-late-base` launched the guest only after the host's successful City of the Damned load. The guest connected
and loaded Surdana. Both games stayed in their own levels. `coop-late-fixed` ran the same scenario with v14. The guest
received the recorded exit during startup, finished loading Surdana, fired the exit and confirmed the City's level
hash. Both games then spawned the other player. Run `python scripts/harness/netplay_two_instances.py --coop-check
late-join --exe dist/DrakanPC/drakan.exe` from the repository root to repeat it.

`coop-late-two-exits-verified` held the guest until the host finished Surdana → City of the Damned → Surdana.
The guest received both exits before loading the intro, then confirmed the City and Surdana in order. Both
players spawned each other's character again in Surdana. Use `--coop-check late-return` to repeat the round trip.

The server sends recorded co-op exits over the same reliable channel used for new exits. The client waits for a
playable level and checks each destination before taking the next exit. The loopback tests cover ordered replay,
live exits after the replay, the 64-exit history limit and a fresh match resetting that limit. Players need builds
using protocol v14 to play together.
