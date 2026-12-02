# Rift Crystal corridor frame rate

Order of the Flame Slot 33 restores Rynn at a junction in Rift Crystal. The saved view faces the long stone corridor, with water visible through the arch on the right. The live game recorded 26 completed world frames per second in a two-second window after F8.

The Windows CPU profile from a copied card put 83% of 3,222 game-thread samples under object rendering. The main vertex routine accounted for 57% inclusive. The scalar guest multiply, add and subtract helpers and the floating-point comparison key accounted for about 22% of samples at the leaf. The DXR pass took a median 2.73 ms in a separate GPU timing run. Lowering the render scale from 5× to 3× or disabling one ray effect at a time gave similar world frame rates.

The recompiled guest now inlines the scalar add, subtract and multiply fast paths and the comparison key. The floating-point helpers still route exceptional results through the existing out-of-line code. A Windows Release compiler comparison checked signed zeros, denormals, the PS2 exponent-255 encodings, and random bit patterns. It found identical results for all 2,000,361 operand pairs. The world model detail, view distance, ray water, frame cadence and native display commit tests passed.

Five alternating pairs loaded the same copied Slot 33 (`39CDCFE303E7`) in Windows Release builds. Each run measured nine seconds of world flips after four seconds of warmup. The RTX 5080 used Direct3D 11 at 3840 × 2160, with 5× internal scale, HD textures, modern water, reflections and ray shadows. Both builds used eager readback. All runs reached the same playable level and exited cleanly.

| Measure | Previous build | Rebuilt game |
| --- | ---: | ---: |
| Median world FPS | 37.08 | 39.77 |
| Range across runs | 28.84–37.61 FPS | 26.42–40.65 FPS |
| Median of per-run 99th-percentile frame times | 39.08 ms | 34.95 ms |

The rebuilt game had higher FPS in four pairs and shorter 99th-percentile frame times in all five. Other processes were active on the host, and the first pair had lower throughput. The comparison uses the earlier Windows performance-review build as its baseline. The rebuilt game also includes the intervening quiver and trial fixes. Logs and measurements are under `build/ootf1-fps`.

The normal installation loaded the live slot with F8 and ran at about 42 FPS in the first seven full gameplay windows. All 204 monitored save files and four settings files matched their pre-build hashes. The build refreshed the character motion archive signature and all 6,148 other entries matched. The native display test failed once with the live game open and passed on its standalone rerun.

## Remaining cost after the rebuild

In a second profile of the saved corridor, object rendering accounted for 82.7% of 5,404 game-thread samples. The two native color routines at `0x186260` and `0x188678` accounted for 52.8% of samples at the leaf. The game thread spent near one full logical CPU during the measured windows. The ray pass took about 3 ms.

A private live trace found 65 repeatedly relit objects. The class and resource records included corridor masonry, with 23 instances of mesh `0x319f8`. Only 15.4% of the traced light sets matched the previous call to the same object. Looking back 64 calls per object raised exact input matches to 23.9%. The eye and specular half vectors changed most frequently, including in the stationary view.

The GPU vertex path, reduced CPU affinity mask, render queue with eager readback, and an above-normal Windows process priority did not establish a steadier frame rate. The 60 Hz guest cadence test produced about 15 world flips per second under the load at the time. The runs shared the workstation with other active processes, and the uncapped baseline varied substantially through the screening series.

In a private diagnostic executable, leaving already computed native colors in place for selected corridor meshes raised median throughput from 24.14 to 58.57 FPS across five alternating windows in one run. The median of the per-window 99th-percentile frame times fell from 48.20 to 25.97 ms. Both paths used the same card and 4K graphics configuration. This diagnostic measured the headroom available with native lighting frozen.

## Staggered highlights on static masonry

The runtime now spreads specular updates for static Rift Crystal masonry over alternate world frames. A piece may reuse its colors for one frame when its model, transform, and diffuse light inputs match and the view-dependent light directions have changed only slightly. It refreshes immediately on larger changes. Each group is evaluated on a different frame. Level loads and save restores clear the saved state.

Five alternating pairs used the same Release executable and copied quicksave. Both paths retained the player's 4K resolution, internal scale, HD textures, modern water, reflections, and ray shadows. Other workloads occupied the CPU during this comparison. Across all five pairs, the new path completed more world frames and lowered the 99th-percentile frame time.

| Measure | Full relighting | Staggered highlights |
| --- | ---: | ---: |
| Median world FPS | 23.86 | 35.55 |
| Range across runs | 23.54–23.96 FPS | 34.85–37.67 FPS |
| Median of per-run 99th-percentile frame times | 47.22 ms | 31.99 ms |

The measured 99th-percentile frame time exceeded the 16.7 ms budget for stable 60 FPS. In a separate visual replay, both paths completed a camera turn, a walk down the corridor, and a second F8 restore. The enabled run recorded 21,060 reused updates out of 45,056 eligible calls. The captures show consistent masonry shading across four sampled views, with torch and character animations at different phases. Evidence is under `build/ootf1-corridor`.

The normal installation loaded the live Slot 33 and averaged 34.85 FPS over the first five full gameplay windows. The runtime logged reused masonry updates with modern water, reflections and ray shadows active. The quicksave and main graphics settings file matched their pre-install hashes. Five targeted runtime tests passed.

## CPU load retest

An 08:22 Brisbane-time sample of the 16-logical-processor host hit 100% total CPU use. Node processes used about 8.4 logical cores, mostly Vitest workers. Microsoft Defender and PowerShell PID 21948 each used about one logical core. The PowerShell process was an OpenCode file search that had been active since 1 December. Two separate Drakan harness instances were running shortly before this sample. No other processes were stopped or reprioritized for the retest.

The separate game-thread profile restored Slot 33 with the installed executable and the same settings. The guest Emotion Engine thread used a median 99% of one logical core and 28.45 ms of CPU per completed world frame. The GS worker used about 54% of a core, the VU1 worker 52%, and the ray worker 27%. During this profile, Node used roughly 5.4 logical cores and the host sampled at 99.7% busy. The timed gameplay window yielded 34.93 FPS with a 33.87 ms 99th-percentile interval. None of its 419 intervals met the 16.67 ms target.

The retest alternated the lighting optimization on and off in the same installed executable, with five launches per mode. Each measurement covered 12 seconds after the copied quicksave had loaded and warmed for three seconds. All ten launches completed and the live save and graphics INI hashes matched. CPU occupancy samples during the test ranged from 89% to 100%.

| Measure | Full relighting | Staggered highlights |
| --- | ---: | ---: |
| Median world FPS | 23.95 | 35.25 |
| Range across runs | 23.64–25.29 FPS | 32.06–37.01 FPS |
| Median of per-run 99th-percentile frame times | 46.37 ms | 32.32 ms |
| Intervals within the 16.67 ms frame budget | 0 of 1,445 | 0 of 2,069 |

One enabled run had a 465.63 ms world-frame interval. The frame audit measured 441.68 ms elapsed in a GS GIF record during that interval. The trace recorded the stall inside the graphics worker and did not resolve its cause. The earlier roughly 42 FPS reading was a live snapshot from a separate launch. It had no concurrent host CPU measurement. Retest logs and process samples are under `build/ootf1-cpu-retest`.

One final visible-window launch with the optimization enabled recorded 34.20 FPS and a 34.44 ms 99th-percentile interval. None of its 409 measured intervals met the 60 FPS deadline. The workstation sampled at 100% busy during this run, with Node averaging about 6.5 logical cores.
