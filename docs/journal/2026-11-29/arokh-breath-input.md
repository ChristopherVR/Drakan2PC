# Arokh breath cycling and Left/Right input (issue #26)

The default wheel actions resolve through the live keymap to `0x4034` and `0x4035`. Changing the breath index
enters the native resource loader through `0x270848`, `0x26d080` and `0x3e07f8`. The loader can take the guest heap
semaphore. An immediate callback on a copied, non-preemptible context cannot resume across that wait.

The input module collects the mounted breath callbacks for the current sample. The native and portable pad hooks run
them through `EeScheduler::invokeCurrentSequence` after leaving the input module's lock. Each callback can yield and
resume before the next one runs. The sequence preserves the resolved command, action ID, timestamp and both edges for
each notch. Direct `CMD:` bindings for the same mounted commands use the same path.

The reporter's follow-up maps Left and Right to the D-pad. The native pad callbacks on Shiverbane were `0x4015` and
`0x4016` with both edges delivered, through the pad's normal guest call. The three supplied Vulkan logs all record
a normal quit through the menus. Every logged pacing sample showed completed flips (193, 42 and 22 samples across
the three sessions). The logs have no input or scheduler trace at the reported stall, so the arrow report remains open.

## Verification

* The input regression test covers on-foot dispatch, both mounted wheel directions and a three-notch scroll.
* Direct3D 11, Shiverbane with one breath: both wheel directions and a three-notch scroll delivered every edge. An
  airborne run held and released Left and Right, then scrolled and moved Arokh forward. Both runs reached scripted quit.
* Direct3D 11, Grimstone with two breaths: the wheel changed the selected index `0 → 1 → 0 → 1`. A single three-notch
  scroll changed it three more times, ending at `0`. The run reached scripted quit.
* Direct3D 11, Wartok Canyons with two breaths in flight: down and up changed the selection `1 → 0 → 1`. A three-notch
  scroll ended at `0`. Arokh then flew forward and the run reached scripted quit.
* An earlier installed Vulkan build also completed the airborne Shiverbane recipe with wheel input, sustained Left/Right
  and rapid taps. It had one breath and used a fresh level start. The reporter's save and stall were not reproduced.
* Patched WebGPU/Vulkan, with GPU vertex processing, scale 3, vsync and uncapped world updates: Shiverbane completed
  sustained and rapid Left/Right input, wheel cycling and further flight. Wartok had two breaths in flight, changed
  selection `1 -> 0 -> 1` with the individual wheel notches and ended at `0` after a three-notch burst. It then flew
  forward and delivered three Left and three Right presses and releases. Both runs quit cleanly.
* Patched WebGPU/Vulkan after restoring a locally generated Shiverbane quicksave from the title screen: all 24 native
  press/release edges arrived in order. Arokh was airborne during the input replay, then the pause menu opened and
  resumed gameplay. The game quit cleanly.

For a repeat report, set `deep_logging = 1` under `[general]` in `drakan.ini`, restart, and load the affected save.
The log includes input edges, frame progress, and, on the PAL build, native command and breath selection traces.
Attach the report ZIP or the session's `drakan.log` after a freeze.

## One setting for a detailed report

The game adds `deep_logging = 0` to existing configurations on launch. Enabling it for the next run supplies the
runtime's detailed logging defaults while keeping explicit developer flag values. The report keeps up to 16 MiB
of log text in this mode. Longer sessions keep the first 64 KiB and the most recent entries.

On Windows with WebGPU/Vulkan, the Shiverbane replay reached a clean quit in both modes. The enabled session log
included the native Left, Right and breath command edges, dragon steering, frame timing, I/O and performance samples.
A run with an injected 12-second guest stall recorded thread stacks in `drakan.log` and resumed. The crash reporter
retained 4 MiB or 16 MiB from an oversized test log according to the run's setting, preserving the startup and tail.
