# Arokh's breath smoke trail: puffs along the path were culled by distance

Report: the converted Order of the Flame poison gas breath (and the native Sonic breath smoke) shows puffs only at
Arokh's mouth; on the PC the poison shot leaves a green trail along its whole path. Previous notes:
[gas-breath-visuals](../2026-11-28/gas-breath-visuals.md) ("Puffs further down the path are not drawn").

## What the engine does

* The breath projectile (engine class `0x10008`, update `0x39ab58`) releases its "Smoke Object" in a loop: the
  accumulator at instance `+0x94` loses the tick's dt (`ctx +0x24`) and gains the "Smoke Period" (instance `+0xf8`)
  per puff, and each puff is placed one step further along the segment from the previous position (`+0xfc`) to the
  current one. So the engine already spreads the puffs along the path; nothing is stuck at the mouth.
* The puff is a sprite animation (engine class `0x10001`, object type 13; converted "Poison Gas Trail" RESOURES 18534:
  initial scale 2, max 4, growth 1/s, destroy at animation end). Measured with a temporary probe on the draw-distance
  test `0x18ba28` (runs `build/harness/bt-trace1`, `bt-trace2`): a puff lives about 1.5 s (median 1.46 s), its card
  radius grows from 184 to about 640 units, consecutive puffs are 820 units apart in those (loaded, 30 to 40 fps) runs.
* The puff's draw distance is the size-based one (`0x17f8d8`: object `+4` mode `0x10000000`, `+0xf8 = radius x 70.71`):
  26,000 to 45,000 units. The projectile flies about 40,000 units a second, so after the first half second the puffs
  are further from the camera than that. 53 % of all distance tests of live puffs failed (10,222 of 19,282 in
  `bt-trace2`): the puffs existed and were hidden by `0x18ba28`.
* From the usual chase view the path runs straight away from the camera behind Arokh's head, so even the drawn puffs
  overlap at the mouth. That is why earlier runs saw "only the mouth": a side view shows the drawn part of the trail.

This is the engine's own rule, so the original PS2 Sonic smoke (same class, card 5993) is culled the same way; the
original was not run on a PS2 here.

## Fix (`drakan_model_detail.cpp`, rule `world::model_detail::effectDrawDistance`)

The model detail hooks already change object `+0xf8` for the length of the `0x18ba28` and `0x189b38` calls. Now a
sprite animation whose distance is size-based (mode `0x10000000` and engine class `0x10001` from its resource record)
uses at least 70,000 units (or the level view distance when that is nearer), at any `[video] draw_distance`. The
stored value never changes; `DRAKAN_EFFECT_DRAW_DISTANCE=0` turns it off (A/B runs). The engine's distance fade still
fades the last quarter.

A first version used the full view distance (153,600 units in Wartok). It drew every puff in flight: while shooting
continuously the render calls of `0x189b38` went from about 51,000 to 92,000 to 157,000 per 5 s and the world rate
dropped by about 10 fps (`bt-fps-on/off-3..5`, water on). Beyond 70,000 units a puff is a few pixels, so the floor was
lowered to 70,000 (the same number as the draw distance taper).

## Evidence (`build/review/breath-trail/`, installed exe and pack, the owner's settings, Wartok card copy `card`)

Side view recipe `r_side4.txt`: Arokh placed at 289792 45000 262000 facing -z, one poison shot, then one `place` 30,000
units to the side facing the path (no holding while shooting), frames 0.3 to 2.2 s after the shot. Before = the same
exe with `DRAKAN_EFFECT_DRAW_DISTANCE=0` (run `bt-s4-off`), after = default (`bt-s4-cap`).

* `compare_poison_side_650ms.png`, `compare_poison_side_1250ms.png`, `compare_poison_side_1800ms.png` (crops, before
  top) and the full frames `before_poison_side_*_full.png`, `after_poison_side_*_full.png`: before, two to ten puffs
  near the camera; after, the trail along the path across the frame, older puffs grey and fading.
* `control_fire_side_650ms_before.png`, `control_fire_side_650ms_after_viewdist_build.png`: fire breath control (wheel
  -1), same recipe: the fire ball and its tail look the same (taken with the view-distance build).
* Sheets: `sheet_s4_off.png`, `sheet_s4_cap.png`, `sheet_s4_fix.png` (view-distance build), `sheet_s4_dd4.png` (draw
  distance x4 with taper off on the old exe, the first hint).

## Frame rate (water on: `GSR_MODERN_WATER=1`, recipe `r_fps.txt`: shot every 0.8 s for 14 s)

World rate from the `[frame-uncapped]` 2 s windows: "flying" = the 8 windows before the shooting, "shooting" = the 7
windows of the shooting. Render calls = `0x189b38` calls per 5 s while shooting (`DRAKAN_MODEL_DETAIL_LOG=1`). Same exe,
A/B by `DRAKAN_EFFECT_DRAW_DISTANCE`, runs alternated; other sessions used the machine at the same time.

| Build | Pair | Flying on / off (fps) | Shooting on / off (fps) | Render calls on / off |
| --- | --- | --- | --- | --- |
| view distance floor | 3 | 94.1 / 93.7 | 50.1 / 65.5 | 102,142 / 44,452 |
| view distance floor | 4 | 91.9 / 92.2 | 59.1 / 69.7 | 126,650 / 47,051 |
| view distance floor | 5 | 92.3 / 92.3 | 61.4 / 52.0 | 126,216 / 35,068 |
| 70,000 floor (installed) | 6 | 91.2 / 92.2 | 47.8 / 63.6 | 59,681 / 43,677 |
| 70,000 floor (installed) | 7 | 91.8 / 93.4 | 57.2 / 55.8 | 68,287 / 38,254 |
| 70,000 floor (installed) | 8 | 92.1 / 92.2 | 57.5 / 79.5 | 70,912 / 53,829 |

No change while not shooting (no breath in flight). While shooting a breath every 0.8 s the shooting windows are noisy
(the "off" runs alone spread from 52 to 80 fps); the mean of the installed pairs is 54.2 against 66.3 fps, about
3 ms a frame, for about 20,000 more render calls per 5 s (each puff is its own VU1 draw). The 70,000 floor halved the
added draws of the view-distance version but the frame-rate difference stayed within the noise of these runs.
Earlier pairs without the model log (`bt-fps-on/off-1..2`) showed the same pattern.

## Not verified / open

* The original PS2 was not run; the conclusion that it culls the Sonic smoke the same way comes from the code.
* The native Sonic smoke was not run with the fix (the Wartok card has fire and poison only).
* The puffs are discrete beads 820 units apart in these runs (spawn count follows the guest tick dt, and the harness
  ran at 30 to 70 fps with other sessions on the machine); at a steady 60 fps or more they should be about half as far
  apart and overlap more. The PC look (a denser, softer cloud) was not compared side by side.
* Every sprite animation with a size-based distance in every level is now drawn to 70,000 units (smoke plumes,
  explosion cards); only Wartok Canyons was run.
* Seen from the usual chase camera, a straight shot still runs behind Arokh's head; the trail shows when the shot
  crosses the view (turning, side or high views).
