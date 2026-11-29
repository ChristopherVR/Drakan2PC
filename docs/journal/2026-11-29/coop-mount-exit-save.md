# Co-op mounts, exits, saves and protocol checks

The baseline had three failures. Ravenshold repeatedly lost the remote rider when Denman's character record was
absent and reported a false dismount. A guest could use its local Surdana exit and enter the City of the Damned before
the host. F8 restored a local save while the match was live. The old dragon and exit checks could report success in
the first two cases because they counted queued spawns and destination loads without checking what caused them.

The deployed PAL build was tested with separate processes and private memory cards over localhost UDP.

| Run under `build/harness/` | Result |
| --- | --- |
| `coop-validation-three-ravens-fallback` | Three players started mounted in Ravenshold. Each saw the other two dragons and two native rider bodies. Receivers used Rynn for unavailable Denman records. The dragons stayed mounted and the native Arokh links stayed intact. |
| `coop-validation-mount` | A test publisher sent two mount and dismount cycles in Surdana. A real guest created the rider and dragon, parked the dragon twice, and reused it on remount. |
| `coop-validation-native-dismount` | Both players began mounted in Ravenshold. The scripted descent and Cross presses left the host mounted, so this run only established the mounted start and live partner replication. |
| `coop-validation-wartok-native` | Both players finished the converted intro and loaded Wartok Canyons. The host dismounted with the native controls, and the guest saw the dragon park. An earlier run produced a native remount on the host while the guest was still blocked in the intro. The synchronized remount was checked with the Surdana publisher. |
| `coop-validation-transition` | The guest's exit probe was blocked in Surdana. The host used the same exit and both loaded the City of the Damned. The guest recorded arrival at the host's level hash and the partner bodies reappeared. |
| `coop-validation-saves` | Both players wrote and returned from F5 quicksaves. The `.rsg` files were present in separate cards. Both F8 attempts were blocked in co-op and both peers continued to receive each other's poses. |
| `coop-validation-offline-a` and `coop-validation-offline-b` | Each player restored a copy of their own quicksave from the title offline and returned to gameplay. |
| `coop-validation-versus` | A two-player Inquisitor's Lair match used separate spawns, replicated and respawned a pickup, blocked arena save and load, and ended at the three-kill limit. The harness now reads spawn indices directly because the runtime prints decimal coordinates. |

The converted intro uses the original disc path with a different display name. The co-op exit guard checks the
original path so each player can finish the opening independently. The guest exit restriction applies once play starts.

From the repository root, run `python scripts/harness/netplay_two_instances.py --coop-check transition` and
`python scripts/harness/netplay_two_instances.py --coop-check saves`. The dragon scenarios use
`python scripts/harness/coop_dragon_ground.py --scenario three-ravens --env DRAKAN_COOP_CHARACTER=1642` and `--scenario mount`.
Pass `--exe dist/DrakanPC/drakan.exe` to test the deployed copy.

The network suite covers password and disc-profile rejection, host and guest authority, loss and migration,
range and packet decoding checks, and localhost UDP. `net_coop_test` now checks that world events and exits use the
reliable channel, while creature snapshots use the unreliable channel. Multiplayer still uses unencrypted UDP with
address-and-port peer association. See [the multiplayer guide](../../guides/multiplayer.md#hosting-over-the-internet).
