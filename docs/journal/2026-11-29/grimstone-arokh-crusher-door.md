# Grimstone Mines: Arokh appears outside the Rock Crusher door

Report (owner, Order of the Flame, OotF 04 - Grimstone Mines): "Arokh was spawned near the 'This must be the crusher'
place when exiting the door, even though we haven't opened it yet for him." Verdict: **the PC level does this itself**;
the converted level carries the same objects and parameters and the engine runs them the same way. No change.
Runs, recipes and scratch scripts: `build/review/arokhspawn/` (`runs/`, `recipes/`, `scratch/`, `pc_detectors.txt`);
not committed.

## The PC objects (`mines.lvl`)

| Id | Class (PC) | Engine | Position | Parameters | Role |
| --- | --- | --- | --- | --- | --- |
| 1994 | `Creature` (detector, Dragon db 2462) | 61 | 188807, 48074, 185132 (unit box, turned 90) | **Task 7 Cave Entrance** (object override; class default 6), Detect Which 2, Outside To Inside, **Does Cave Entrance Teleport? 1** (class default, kept), no links | at the Rock Crusher Door 1182 (189183, 47050, 186270): when Rynn comes out of the crusher cave, Arokh is teleported to meet her |
| 1995 | `Creature` | 61 | 197083, 41518, 199680 (scale 3, 1, 1) | **Task 9 Teleport Dragon**, Inside To Outside, Detect Only Once 0, Dragon Takes Off Upon Teleport 1; links 1996 | at the small force field 124, east end of the same chamber |
| 1996 | `Dragon Detector` (marker) | 17 | 185941, 41098, 202197 | | where 1995 puts Arokh, in the chamber |
| 1992, 1993 | `Creature` | 61 | 189472, 45268, 250912 / 164960, 46024, 245622 | Task 7, Inside To Outside, **Does Cave Entrance Teleport? 0** (object overrides) | cave entrances to the south where Arokh is *not* teleported |
| 907, 124 | `Force dorr` | 74 | 157696, 63125, 179264 / 195560, 41629, 199651 | | both switched off by `Grim Power Count` 428 (start 4, the four Release Levers 405 / 409 / 414 / 418) |

The PC enum (`Dragon.rfl` string at 0x192537) is `Transfer Link, Enable/Disable Saving, Message Screen, No-Fly Zone, Play
Sequence, Reserved, Trigger Only, Cave Entrance, Message, Teleport Dragon`: the same ordinals as the PS2 table (`logic.ts`
`FIELD_ENUMS`), so 7 and 9 mean the same on both. The level designer set Task 7 on 1994 by hand and left its teleport on,
while turning teleport off on the two southern cave entrances: Arokh meeting Rynn at the crusher door is intended. 1995 /
1996 put him in the same chamber again when Rynn leaves through field 124. Field 907 is not his way into that chamber: it
stands in the dragon tunnel west of it (both sides of the field are tunnel; the lit chamber is east of it), and the
levers open that tunnel.

## The conversion

`OOTF04ES.LVL` of the installed pack (`ps2dump.mts`): 1994 / 1995 / 1996 / 907 / 1940 keep their ids, positions, scales,
links and overrides; the detector classes are new classes with the PC class defaults (logic classes keep PC defaults,
`ootfclass.ts` `keepsPcDefaults`).

## In game

* `runs/door1` (owner's 06:29 quicksave `build/review/crusher/card_q`, `DRAKAN_GAME=d1`, private copy
  `build/ootf-run/play-arokhspawn`): Arokh at 188560, 45746, 256345 (south, outside); Rynn placed inside the crusher door
  (189000, 47200, 182500) and walked out through it: 2 s later Arokh is at 189153, 50789, 192194, then lands at 190268,
  47800, 189150 beside her (`s06.png`: Arokh, a Blade Dragon and two Scavengers in the chamber). That is detector 1994.
* `runs/westward` (owner's 13:35 quicksave `build/review/gate/card_q`): mounted Arokh placed east of field 907 and flown
  west stops at x 160788; the `fly1` run of the gate review stopped at x 154624 from the west. Power Count 428 is 4 in
  that save (no lever pulled), and the field holds both ways.

## Open

* How the owner's Arokh got to the west side of field 907 (x 151952 in the 13:35 save) with no lever pulled was not traced
  (the chamber may open to the outside elsewhere); it is the gate review's question.
* The PC game was not run; the PC verdict rests on its data (the same objects, enum and parameters) and the shared engine
  logic, not on a PC playthrough or a disassembly of the PC Cave Entrance code.
