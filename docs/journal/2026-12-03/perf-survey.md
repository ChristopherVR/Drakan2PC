# Performance survey across the Order of the Flame levels (2026-12-03)

Settings are those of the player's `drakan.ini`: 3840x2160 borderless, render scale auto (5, a 2560x2560 internal
target), HD textures, anisotropic 16, modern water, ray reflections and ray shadows on, DLSS off, uncapped world rate,
CPU vertex processing, terrain batching off. RTX-class GPU, all runs Release from `build/final-game`.

## Where each level is limited

Each level started with `DRAKAN_START_LEVEL` (or a save loaded with F8), view held still for 8 to 18 s, then walked
forward for 19 to 37 s. `PS2X_PERF=1` gives the thread loads; `nvidia-smi` the GPU load.

| Scene | still fps | walk fps | Limit |
| --- | ---: | ---: | --- |
| Wartok Canyons start | 49.6 | 90.9 | GS worker 98 % |
| Mines | 71.4 | 79.0 | game thread 95 %, GPU 59 % |
| Rift start | 75.1 | 135 | GPU 98 % |
| Grotto | 80.2 | 132 | |
| Ruined Village start | 90.3 | 81.4 | GS worker 90 % |
| Islands Night | 83.8 | 124 | GPU 98 % |
| Volcanic | 116 | 124 | |
| Alwarren | 194 | 137 | GPU 97 % |
| Islands | 173 | 199 | GPU 97 % |
| Succubus Lair | 156 | 174 | GPU 97 % |

Three groups: the GS worker (the thread that turns the game's GS packets into Direct3D draws) at Wartok and the
Ruined Village, the game thread at the Mines and in the Rift Crystal corridor, and the GPU nearly everywhere else.

## Native per-vertex model lighting

The model relight routine `0x186260` was 39 % of the game thread's own samples in the Rift Crystal corridor. Its
vertex loop (`0x1870a0..0x1879c4`) now runs natively (`drakan_vertex_lighting.cpp`): a hook on the normals getter
`0x185a00`, active only for the call at `0x187048`, does the loop and returns zero, so the guest takes its own
empty-normals tail. Every floating-point step goes through the PS2 FPU helpers in the guest's order.

`DRAKAN_NATIVE_VERTEX_LIGHTING_VERIFY=1` lights every vertex both ways and compares the words: 9.7 million vertex
colours over the Mines, the Lair and the Rift, 0 different. Switch: `[video] native_vertex_lighting` (default 1).

Outside the Rift corridor the loop is small: the Mines light about 160 000 vertices a second through it, and an
in-run toggle there showed no measurable game-thread change (11.06 ms guest against 11.66 ms native per frame, inside
the walk's noise). The Mines game thread is flat: terrain drawing 34 % inclusive, objects 20 %, the scheduler 9 %,
the ray scene capture 8 %, DMA chain allocations 5 %.

## GS worker: reading back write-combined vertex memory

A GS worker stack profile at the Wartok start (`PS2X_HOSTPROF_STACKS_THREAD=GSWorker`) put 20.3 % of its samples in
the self time of `mapVertices`, all on four loads in one loop: the right clip-guard pass read every vertex's `x` back
from the mapped Direct3D 11 vertex buffer. That memory is write-combined; a CPU read from it is uncached. The loop now
tests the source copy (`beginVertices` copied it there byte for byte) and only stores to the mapped buffer. Same
results by construction.

Second profile with the fix: `mapVertices` went from 25.9 % to 8.2 % of the GS worker inclusive, 20.3 % to 1.7 %
self.

## GS worker shortcuts on by default

`GSR_CPU_CUTS` (texture resolve, target row refresh and palette hash shortcuts) was opt-in. In-run toggles at Wartok
with the view held: 56.7 fps and 16.93 ms GS worker per frame with the shortcuts, 54.7 fps and 17.77 ms without.
`GSR_CPU_OFFLOAD_VERIFY=1` at Wartok, the Ruined Village and Islands Night: 436 000 target refreshes, 9.67 million
texture flushes and 8.99 million palette hashes skipped, 0 differ, 0 collide. Now on; `GSR_CPU_CUTS=0` turns them off.

Terrain batching toggled the same way at Wartok gave 54.7 against 56.1 fps: no gain, left off.

## GPU-bound levels

`GSR_GPU_PASS_TIMING=1` at the Islands Night and Rift starts: about 12 ms of GPU per frame, of which the guide pass
(where the ray-traced effects run) is 8.5 to 9 ms and the overlay 2.3 to 3 ms. `GSR_RAY_GPU_TIMING=1` splits the ray
pass: acceleration structure update 0.6 to 0.7 ms, half-resolution shadows 1.1 ms, composition 6.0 to 6.6 ms. The
composition traces one camera ray per pixel of the 2560x2560 target to find the water before it shades, because both
scenes contain water (`dry_compose=0`). That pass is the largest single GPU cost and the next target: finding the
water from the raster instead of a ray, or composing at the half resolution the shadows use. Not changed today.

## Null release call at 0x10a45c

One Wartok direct start under the host profiler stopped while loading with
`[guest-branch:missing-target] JALR source=0x10a45c target=0x0` (s0 `0x805b10`, a2 0). The same address stopped a
Ravenshold load on 2026-11-14 (once in 135 runs); on 2026-11-01 and 2026-11-12 it was one of several addresses hit by
converted-level heap corruption, which was fixed in the converter then.

This time it is the game's own code. `0x10a340` resolves the handles at +0x50, +0x5c and +0x78 of a controller through
`0x112118` into +0x44, +0x48 and +0x4c, and releases them (type pointer at +0x18, slot +0x64, `a1 = 0`) when a target
has gone (null, or flags byte 8 with both low bits set). When +0x50 is empty it never fills +0x44, yet a gone +0x5c
(call at `0x10a3e4`) or +0x78 target (call at `0x10a45c`) releases +0x44 without the null test the other two releases
have. With +0x44 null the call reads the type pointer from address 0x18; the runtime's low memory is zero, so the
target is 0. The code after either call clears +0x44 and releases +0x48 and +0x4c, which is what is wanted with no
+0x44 object, so both calls join the existing null-call recovery list (`drakan_null_call_recovery.h`, the same rule as
`0x10aa6c` in 0x10a980). It logs `[recovered] call through a null vtable slot at 0x10a45c skipped`.

Eight more Wartok starts on the installed build with the same profiler settings: no stop, no recovery (the case is
rare). `null_call_recovery_policy_test` covers the two sites and the three checked releases that stay strict.

Other stops in the logs since 2026-11-15: `0x433024` (a save index pointing at junk, `s0=0x2824b7a7`) in another
session's Lair objectives baseline run, fixed since; and a host access violation reading `0x12e8` on guest thread 6 in
two 2026-12-02 window-mode runs (`build/issue31/live-*`), from an executable that no longer exists, so its code cannot
be located. Neither reproduced today.

## Before and after

The installed `dist/DrakanPC/drakan.exe` against the new build, alternating, three repeats per scene, view held
still, the player's ini. Plain fps did not separate the builds: the host load changed between repeats (the same
executable at the same view ran 42 to 58 fps at Wartok, with its game thread at 11.7 to 17.9 ms a frame). Each run's
GS worker time divided by its game-thread time cancels that load:

| Scene | GS / game thread, installed | GS / game thread, new |
| --- | --- | --- |
| Wartok Canyons start | 1.27, 1.44, 1.29 | 1.04, 1.08, 0.99 |
| Ruined Village start | 1.07, 1.13, 1.09 | 0.89, 0.89, 0.93 |
| Mines | 0.68, 0.75, 0.66 | 0.68, 0.68, 0.65 |

At Wartok the GS worker no longer sets the frame rate on its own; the game thread and the VU1 worker now cost about
the same, so the next gain there has to come from all three. A clean fps figure needs a quiet machine.
