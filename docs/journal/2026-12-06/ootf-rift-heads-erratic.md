# Rift World heads: erratic drawing, movement and attacks

User report after the portal fix (`ootf-rift-heads-portal.md`): the heads vanished a short way off, did not use
their abilities and flickered around. One head took 16 breaths without damage, and the ending was unverified.

## Method

A private copy of `dist/DrakanPC` without `textures/` in `build/ootf-run/play-rift-erratic/play`, with the user's
`drakan.ini`, loaded a copy of the Slot 33 quicksave with F8. The harness
`build/ootf-run/play-rift-erratic/trace_rift.py` (on top of `scripts/harness/live_drive.py`) logs every frame per
head: position, matrix (scale, yaw, up), bounding sphere `+0xe8`, radius, draw distance `+0xf8`, flags, cell,
clip id and time, NPC target and HP. It places Arokh at set distances, flies, hovers and kills the heads.
A diagnostic build bracketed the actor flush (0x142e50), the world update and the render distance test (0x18ba28).

## Root causes

**Vanishing.** The converter gave every converted character a 35000 draw distance (`+0xf8`). The render test
(0x18ba28) culls by `min(+0xf8, view distance) + radius`, measured from the neck base on the portal floor. In the
baseline run the heads were missing in the radial shots at 32000 and 40000 and drawn at 26000 or less. A second
cause made them look gone even close by. Saves from the 0.27-scale packs keep `1/0.27 = 3.7037` in the actor's
inverse scale (`+0x44..+0x4c`). The engine rebuilds the matrix with it every frame, so between the runtime's
corrections the heads were a stub at the portal. Head 1 had scale 0.27 in 1319 of 2464 samples, head 2 in 2036.

**Flicker and jumps.** The Primitive Giant controller (0x2df290, message 8, the per-frame update) still walked the
heads along their saved path toward the old altar (y 100800) and turned them. The diagnostic build showed every
frame entering the flush with the heads displaced (for example at `(327235, 100500, 191650)` in cell 140), and the
runtime snapping them back in the flush. The render saw the snapped position, but the yaw changed about 0.05 rad a
frame, and projectile and collision queries during the update saw the displaced actor. The native move
(0x17ea70) was never called for the heads, so the old move-delta hook could not stop it.

**No visible attacks.** The idle clip (7688, "ready") was flagged play-once-and-hold in the pack. The converter
fills the head's Sleep Death and Idle Death fields with the idle clip, and the pipeline flags every death clip as
hold. The idle froze at 2.0 s, and the runtime's breath clip only started when the native target `+0x244` was
set, which depended on the walking AI.

**Immune head.** The 16-breath head in the earlier run was struck while the native update had it displaced.
In this session's first kill run, two heads were still under the native update after the load. The level-load
scan had judged them "still surfacing" before their flags and clips were restored, and their bounding spheres
stayed at the neck base. Lock-on and Arokh's shots went to the other heads. The runtime now hands a head over
0.25 s after it is up without its summoning clip.

The bounding sphere holds the engine's whole-model bound (near the portal floor, offset sideways by the neck)
between the world update and the runtime's flush, and the head joint after it. The render and lock-on code run
after the flush. The trace sampler, which reads asynchronously, catches both values.

## Fix

* Converter (`editor/packages/formats`): `characterDrawDistance` gives the Rift head model (`drevil(h)`) 110000,
  the value already used for dragons. The head's Sleep Death and Idle Death fields get the death clip, so the
  idle loops. Tests cover both.
* Runtime (`drakan_rift_boss.cpp`), simplified: the native Giant update (message 8) is skipped for a living
  head once it has surfaced, while other messages (damage, death) still run. The runtime writes inverse scale 1 on
  load, turns each head toward Arokh at 1.2 rad/s with an upright unit-scale matrix, keeps the sphere on the
  head joint, returns to the looping idle after a breath or hit clip, and starts a breath wind-up when Arokh is
  within 20000 of the head joint. It no longer depends on the native target. The guest calls of one flush run
  in one sequence. A `[rift-boss] head ... breathes at Arokh` line logs every launch.

The pack keeps save build `493b53de681b8791` and save revision 11, so the Rift Crystal removal and the
Runeblade glow stay. Slot 33 upgraded from revision 10 on load as before.

## Verification

All under `build/ootf-run/play-rift-erratic/runs/`. The final runs used the installed `dist` build.

* `final-trace` (no god option), 3475 frames: all four heads kept scale 1.0, cell 73, one position, draw
  distance 110000 and 250 HP; the idle looped (2.0 s wraps), breath clips played. Radial shots
  (`sheet_radial.png`, `radial_40000_b.png` in `fix3`) show the heads at 40000. Seven launches from all four
  heads. The heads killed Arokh during the hover (`sheet_hover.png`: projectiles, the health globe empties). The
  stepped flight from 6000 to 46000 and back then ran with Arokh dead (`sheet_step_away.png`,
  `sheet_step_back.png`, death banner on top): the heads stay drawn at every step.
* `final-away` (god option): the same stepped flight with Arokh alive (`sheet_away.png`, `sheet_back.png`).
* `final-kill` (god option): attack input (left click) with F lock-on killed all four heads in 20 HP steps.
  Head 3 died to shots aimed at head 2 (the lock chose it). The ending timer ran, the white ending flash
  followed, and the game reached credits screen 19 (`credits.png` is black at that moment). Ten launches came
  from three heads.
* Yaw changes by at most 0.06 rad per world tick (1.2 rad/s); larger steps in the trace come only right after a
  harness teleport, when the world catches up several ticks.

Formats tests passed (895) and typecheck was clean. Runtime ctest passed 192 of 193 under load; `precise_sleep`
(a timing test) failed with a game running alongside and passed when run alone.

Slot 33 SHA-256 before and after, in `dist` and in the private card:
`4e7d3d2cc859d74fe26f07c0b8003f37357f615b4333be0a28ed0f324cbaefaf`.

Not covered: the wake cinematic and the summoning handover on a fresh Delon defeat (the handover code waits for
the summoning clip, but no run started before the heads surfaced), and co-op.
