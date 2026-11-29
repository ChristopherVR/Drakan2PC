# Grimstone Mines: the generator crank lifted the counterweight but left the crank and lever behind

Report (owner, Order of the Flame, OotF 04 - Grimstone Mines, quicksave of 16:00): "the generator: trying to pull the
lever to move the platform up takes it up but the lever doesn't follow, so it causes a game breaking bug." Cause: the
November 28 rope fix ([pulley platform](../2026-11-28/grimstone-pulley-platform.md)) deliberately left switches out of
the objects a winding rope keeps moved. Fixed in `drakan_frame_rate.h` (`ropeLengthHook`); no converter or pack change.

Runs, RAM dumps, recipes and scratch scripts: `build/review/lever/` (`runs/`, `recipes/`, `scratch/gen.py` lists the
generator objects from a RAM dump, `scratch/ffdiff.py` diffs a force field between two dumps); not committed.

## 1. What the PC level intends

PC data (`Mountain World/Grimstone Mines/mines.lvl`), same ids in the pack. Four cables over the green crystal
generator, each carrying an assembly Rynn stands on:

| Cable (engine 73) | Links (carried) | Start / final length, rate |
| --- | --- | --- |
| 63 Cable N | 60 CounterWeight, 405 Release Lever, 404 Pulley Crank, 66 Pulley Wheel | 3 / 1 lu, 0.1 lu/s, swing 0.03 |
| 107 Cable W | 408 crank, 409 lever, 58 counterweight, 104 and 407 wheels | 3 / 1 lu, swing 0.025 |
| 103 Cable S | 57 counterweight, 414 lever, 102 and 411 wheels, 412 crank | 4.25 / 1 lu, swing 0.025 |
| 106 Cable E | 416 crank, 418 lever, 59 counterweight, 415 wheel | 3 / 3 lu (cranking does not wind it) |

The crank and the release lever stand on the counterweight assembly at the cable's end (Cable N's end at y 26,515;
crank 26,565, lever 26,035, wheel 26,609). Each crank turn (`Pulley Crank`, switch type 2, 3 s) sends "on" to its cable,
which winds 0.3 lu (about 616 units) and lifts the whole assembly with Rynn on it. The `Release Lever` messages its cable
(On Trigger Drop, 6 s pause: the counterweight falls onto the generator) and `Grim Power Count` #428 (start 4), which at
0 switches off force fields #907 and #124. The cable is the only thing that links to the crank and lever besides their
own counter and timer links: those cable links are what carries them, not a message path (the switches message the
cable through their own links).

## 2. Cause

`ropeLengthHook` shifts the carried-group offsets by the wind so the group update (`3ab1f8`) keeps the load where the
length change moved it. On November 28 it skipped entries of runtime class 0x1000d (switches), on the assumption that
the cables link their crank and lever only to message them and that natively they stay put. So each crank turn lifted
the counterweight, the wheel and Rynn 616 units while the crank and lever were put back at their old offsets: after one
or two turns both were below Rynn's feet inside the assembly, and the release lever could no longer be reached, so the
counter could not reach 0.

## 3. Fix

The offset shift now applies to every carried entry (the class filter `ropeWindsCarried` and its class lookup are
gone). Pulley platform #516 carries only its wheel #860 and platform #859, so it is unaffected.

## 4. Evidence (owner's quicksave, `DRAKAN_GAME=d1`)

| Run | What | RAM |
| --- | --- | --- |
| `runs/crankN` (before, deployed executable) | one crank turn at Pulley Crank 404 | Cable N 6,144 -> 5,528; counterweight y 25,920 -> 26,536, Rynn 26,401 -> 27,014; crank stays 26,576, lever stays 26,045 |
| `runs/crankN-fix` | same, fixed build | counterweight 25,918 -> 26,538; crank 26,576 -> 27,192 (c4), lever 26,045 -> 26,658 |
| `runs/fullN-fix` | 9 turns, then the release lever | Cable N 6,144 -> 3,058; crank 26,576 -> 29,600, lever 26,045 -> 29,070, Rynn 26,402 -> 29,427 (stands at the crank throughout); lever pulled from the top: counter 4 -> 3, cable state 2 (drop) |
| `runs/all4d-fix1` | each cable: crank (3 turns; E: 1), ride up, pull its release lever | counter 4 -> 3 (N) -> 2 (W) -> 1 (S) -> 0 (E); force fields #907 and #124: object word +4 0x1800b151 -> 0x1840b151 / 0x18003151 -> 0x18403151 and data +38 0 -> 5,491.9 as soon as the counter reaches 0 (unchanged at counter 1) |
| `runs/pulley-q` | pulley platform, quicksave Slot 33 (`grimstone-pulley/card33q`) | platform #859 y 44,551 -> 50,091, wheel -> 50,813 |

Pictures: `runs/fullN-fix/n1.png` (Rynn at the crank housing after nine turns, on the risen assembly),
`runs/all4d-fix1/*.png` (each step), `runs/pulley-q/q13.png`.

## 5. Notes and open points

* Harness lever pulls are unreliable: the assembly swings under Rynn while `place` holds her, so a fixed placement
  misses the lever now and then (`runs/all4b-fix` and `all4c-fix` got three of four, `all4d-fix2`, run while other
  runs shared the machine, one). The
  misses are placement, not the game: the counter only ever moved on a pull that reached its lever.
* Pulling a release lever while riding drops the assembly with Rynn on it into the shaft below (y about 5,000); she
  survived in every run. Whether the PC game expects her to step off during the 6 s pause was not checked.
* `grimstone-pulley/card33` holds the owner's Slot 2 (rope already wound, platform down), not the pre-lever quicksave;
  use `card33q` to replay the pulley lift.
* The PC game was not run; that crank and lever ride with their cable is read from the level (links, positions) and
  from the gameplay (Rynn rides the assembly while cranking).
