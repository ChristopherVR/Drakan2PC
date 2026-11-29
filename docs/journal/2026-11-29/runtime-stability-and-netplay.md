# Runtime stability and multiplayer review

## Changes

- Windows and POSIX UDP share the same 512-datagram budget per receive pass. The caller gets control between passes, even
  when more traffic is waiting. Packet size and ACK window checks run before peer liveness updates. Unreliable sends and
  control packets use fixed buffers, and immediate reliable sends allocate only their retained packet buffer.
- The co-op authority accepts up to 256 pending creature hit claims. Unresolved pickup keys are capped at 1,024 per level
  and enter the catch-up history only after the local world identifies them as pickups. Chest RNG updates come from the
  co-op authority and apply to known chest keys. Both the server and the receiving client enforce that role. The server
  limits catch-up requests to one per guest per second.
- The multiplayer guide directs remote games through a private VPN. The current UDP wire format carries lobby passwords
  and game traffic in plaintext and identifies peers by address and port. An authenticated, encrypted transport is still
  needed for direct public hosting.

## Windows verification

The installed PAL build was used for the game baseline. A scripted Surdana run reported a median 99.5 completed world
frames per second, with a 9.92 ms median and 21.37 ms 99th-percentile world frame interval. The measurements reflect the
local renderer settings and machine load. A separate 163-second run loaded the intro and Surdana, then completed two
round trips between Surdana and the City of the Damned. It exited with code 0. At three-second sampling intervals the
process peaked at 2,949 MiB of private memory. In the final Surdana stay it fell from 2,501 MiB to 2,020 MiB before
shutdown. The handle count fell from
819 to 783 in the same stay. These are short solo observations from the installed executable. GPU memory, long-duration
leaks and multiplayer frame pacing remain unmeasured.
The [12 November memory run](../2026-11-12/perf-round2.md#memory) covered a longer stationary stay in the City of the
Damned on an older build. This run adds repeated level transitions.

A fresh MSVC AddressSanitizer build passed all 13 focused multiplayer and co-op checks, including the in-process match
and authority migration tests. Windows AddressSanitizer covers invalid memory access. LeakSanitizer coverage requires
the Linux build. The Windows environment failed to deliver even a plain localhost UDP datagram, and both the baseline
and rebuilt UDP smoke tests timed out on connection. MSBuild's SDK registry lookup also blocked the full game rebuild.
The changed co-op game source compiled directly using the existing game's Release settings. Live verification of the
updated executable remains open.

The ray-water lost-signal test timed out in parallel and passed two standalone Release runs and one standalone
AddressSanitizer run with a longer process deadline. The watchdog released the shared fence in about 0.36–0.39 seconds
once the test submitted the affected frame.
The broader AddressSanitizer run also timed out in ray water, world readback and renderer teardown. The Release baseline
passed all three. The extended sanitizer renderer checks ended before every case could be verified.

## Follow-up

- The HLE host used to stay allocated because its resource worker, statistics thread and sound pump were detached.
  Those threads now stop and join during teardown. Pending resource jobs are cleared and the guest-latency wait
  checks for shutdown before issuing more work. Once the renderer is stopped, the host releases the disc source and
  audio state and clears the references held by the UI and subtitle track.
- Guest co-op pose buffering now expires on level and session changes and accepts only locally keyed creatures once
  the level is ready. It stages at most 1,024 creature keys before keying. Limited world coordinates protect the
  engine's spatial data, and a host keeps one outstanding unreliable creature batch.
- A longer baseline run completed all 24 requested transitions between Surdana and the City of the Damned. Over 331
  seconds the private-memory median fell from 2,388 MiB in the first sampled gameplay window to 2,018 MiB in the
  last. The final sample before the scripted quit was 1,938 MiB. The handle count settled near 790 and the game
  exited with code 0. The run measured process memory and handles.
- The normal incremental Windows build recovered with explicit SDK and toolset paths and single-node MSBuild.
  Release ray water, lost-signal recovery, world readback and renderer teardown all passed in a serial run.
- The rebuilt player completed 12 transitions and exited with code 0 in 166 seconds. It ended gameplay at 1,952 MiB
  of private memory and 792 handles. The HLE phase took 12 ms with I/O statistics enabled. The 13 multiplayer
  checks and seven headless renderer and audio checks passed under Windows AddressSanitizer.
- A second scripted run quit during startup with resource latency deliberately increased. The resource worker
  had completed two batches before the quit. The game exited with code 0 and HLE teardown again took 12 ms.
- The final executable was deployed to `dist/DrakanPC`. The native two-player harness loaded Surdana in both
  instances, but the host's local client and the guest both timed out before joining. A plain localhost UDP
  datagram and the UDP smoke test also timed out in this environment. In-process multiplayer tests passed.
  Direct public hosting still uses the existing unencrypted UDP protocol.
