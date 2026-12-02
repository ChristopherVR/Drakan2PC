# Integrated graphics and low-end CPU performance

Direct3D 11 now uses native 1× internal resolution on adapters that report unified memory when
the render scale is set to Auto. The window or fullscreen output keeps its selected size. At 2×,
an internal target has four times as many pixels as at 1×. Players can select a fixed scale in PC
Settings when the GPU has enough headroom for a sharper image. The renderer logs the applied
scale and the Auto limit.

The PAL game now blocks for the current GS readback at its known store-image routine. It used to
poll the FINISH register repeatedly before waiting. Removing that spin frees CPU time for the
GS and VU1 workers without introducing the one-frame-old data used by the optional frame queue.

The settings host asks for ray capabilities during startup. That used to start the ray pipeline
even with modern water, shadows, reflections and global illumination disabled. One cold AMD
driver run spent 33.7 seconds building those pipelines on a background thread. The new query
leaves the settings selectable and defers the build until a ray effect is enabled. Hardware
support is confirmed when the pass is built. Builds without DXR keep the unsupported state.

## Gameplay measurements

The Windows PAL build used a Ryzen 7 9800X3D and selected either the on-chip AMD Radeon graphics
or the RTX 5080 by DXGI adapter index. Each pair used the same Release executable, game data and
pose. The runs used 1904 × 993 windowed output, sound on, and uncapped world and presentation
rates. VSync, HD textures, live texture upscaling, DLSS and ray effects were off. The harness
ran one benchmark instance at a time without taking focus. Other game and build processes were
intermittently active on the host. Results are specific to this system and test setup.

The GPU comparison changes only `GSR_AUTO_SCALE_UMA=0` versus its default. It compares 2× to 1×
on the integrated GPU in a private copy of an Order of the Flame Rift Crystal save and in the
original Surdana level. The CPU comparison holds scale at 1× on each GPU and changes
`PS2X_READBACK=poll` to the default. It restricts the game to three logical processors with
`DRAKAN_CPU_AFFINITY=0x15`. This measures scheduling pressure on the test CPU. A physical older
CPU may have different single-thread performance, cache size and SIMD support.

The harness checks that the expected level and adapter appear in the log, captures the view and
requires a scripted quit with exit code zero. The result counts completed world flips over full
two-second windows after warm-up. CPU work is the runtime's `ee_ms/flip2` and the poll count is
`finish_polls/s` divided by `flips2/s`, both from the same gameplay section. Profiling runs with
GPU timers are separate from the repeated comparisons.

### Integrated GPU

| Stationary view | Usual Auto at 2×, world FPS | New Auto at 1×, world FPS | Gain |
| --- | ---: | ---: | ---: |
| Rift Crystal chamber | 40.94 (39.64–41.11) | 111.35 (111.03–112.56) | 2.72× |
| Surdana arrival | 15.56 (15.46–15.62) | 46.96 (46.57–47.03) | 3.02× |

Each result is the median and range of five alternating runs per setting. The startup scale
log and the gameplay screenshots confirm the native render in all five Auto runs per scene.

In Surdana's diagnostic runs, the 2× world draw took 14.1 ms of GPU time in the final full
120-frame sample. At 1×, the world draw took 2.4 to 3.8 ms across the last five samples. The
full-size presentation blit stayed around 2.3 to 2.5 ms per completed world. Surdana did not
issue probe readbacks in the sampled view.

### Constrained CPU

On the RTX 5080 with three logical processors available, the Rift Crystal frame-rate ranges
overlapped. Polling produced a median 229.38 FPS (143.75–296.93) and blocking readback produced
236.72 FPS (203.69–252.25) over five alternating runs each. Median EE CPU time per world frame
was 4.41 ms (3.34–6.82) and 4.04 ms (3.46–4.63), respectively. About 12,530 FINISH polls per
frame fell to one, with one current-image readback per world frame. The polling reduction
reproduced in every run. The noisy throughput comparison is inconclusive.

On the integrated AMD GPU with the same three-processor mask, polling took 7.88 ms of EE CPU
time per world frame (6.90–9.20) and blocking readback took 4.17 ms (3.52–5.19). All five pairs
used less EE time. Median throughput was 112.26 FPS (97.31–113.57) with polling and 112.82 FPS
(111.30–113.89) with blocking readback. The benefit in this view is 47% less game-thread CPU
time with similar throughput. The median poll count fell from about 256,000 to one per frame.

The four comparison groups completed 40 runs. The logs, screenshots and local measurement
script are under `build/low-end-review/`, `build/low-end-*-final.log` and `build/low_end_review.py`.

## Verification

The Windows Release build passed the native display commit, world readback, render-target
readback, ray status and ray loader checks. The display test covers repeated resize within
the Auto limit and switching back to a higher fixed scale. The AMD gameplay logs with ray
effects disabled did not start a ray pipeline. With a fixed 2× scale and shadows enabled,
Rift Crystal loaded, drew the DXR shadow pass and exited cleanly. In that separate smoke run
the 1024 × 1024 ray pass took about 283–291 ms per frame on this GPU, mostly in composition.

## Remaining limits

- When the GPU is already busy, freeing up the EE thread can reduce CPU load while the same
  render and transfer work still sets the frame rate. Probe readbacks continue to wait for
  preceding work to finish in the ordered render stream.
- A higher internal render scale remains expensive on integrated graphics. Higher output
  resolutions also increase the final presentation cost. The test host presented the AMD
  adapter's output through the desktop of a two-adapter system.
- Native 1× has more visible aliasing at the same output size. Both the earlier fixed-1× capture
  and the new Auto capture show thin bright lines next to the HUD orbs.
- The new Auto scale policy is specific to Windows Direct3D 11. Native WebGPU and the browser
  renderer need their own integrated-GPU captures. A complete minimum-spec decision also needs
  physical older CPUs, an Intel integrated GPU, and sustained outdoor flight and combat tests.
- MSVC builds the generated guest code with `/arch:AVX2`. Supporting pre-AVX2 Windows CPUs needs
  a compatible generated-code build and hardware validation.
