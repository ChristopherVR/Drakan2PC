# Grimstone Mines: Rynn repeats "This must be the crusher"

Report (owner, Order of the Flame, OotF 04 - Grimstone Mines, quicksave Slot33 of 29 November 06:29): "Rynn keeps
repeating 'This must be the crusher' and nothing changes." Runs, decompiled functions, packs and scratch scripts:
`build/review/crusher/` (`runs/`, `dec/`, `ootf/`, `scratch/`, `recipes/`, `card_q` = copy of the owner's Slot33 and
Settings, `card_fx` = the repaired copy); not committed.

## The PC objects

`mines.lvl`: the line is `System.sdb` sound 352 "This must be the crusher", named only by object 2676.

| Id | Class (PC) | Engine | Position | Role |
| --- | --- | --- | --- | --- |
| 2674 | `Sound Trigger` (FX 3094) | 61 detector | 187360, 44982, 159200 (box 3 x 1 x 0.3 cells) | Detect Only Once; links 2676 |
| 2676 | `Sound Trigger` (Grimstone 3489) | 6 sound | 189568, 44349, 155808 | Sounds = the line; no links |
| 2680 / 2681 | the same pair | 61 / 6 | 229193, 26660, 184544 / 223584, 77848, 184512 | "There's got to be a way to destr..." (RESOURES 617, `30269`), near the crank cables |

The PC class 3489 defaults: Play Mode 3, Location 2. The enum labels (`Dragon.rfl`): Play Mode `Once, Looping,
Intermittent, Triggered, Looping+Triggered`, Location `Effect Site, Player, Camera`. So on the PC the line plays once,
at the camera, when Rynn walks into the detector. No other object listens to it: the line is a bark, and nothing in
the level waits for it (the crushers run from Switch 402).

## Cause

The converter name-maps class 3489 onto the disc's `Sound Trigger` (LEVEL1ON 1016, engine 6), whose defaults are
Play Mode 1, Location 0. The PS2 enums (`SCES_500.06` strings) are `Once, Continuous, Intermittent, Triggered+Once,
Triggered+Continuous, Triggered+Intermittent` and `Effect Site, Player, Camera, Rynn, Arokh`: the same numbers for
the PC values. The object sets only `Sounds`, so it took the disc defaults: **Continuous**, at the object. The engine-6
update (`403f78`, param 1 = Play Mode) restarts the clip whenever it ends, from the level start, so whoever stands within
its range hears the line every 1.5 s. Engine 6 was not among the classes that keep their PC class defaults
(`ootfclass.ts` `PC_DEFAULTS_RFL` held only Rigid Bodies and Ground Objects, plus the logic classes).

Evidence (`DRAKAN_SND_DBG=1`, `[play]` lines, sound id `3026b` = RESOURES 619 "This must be the crusher"):

| Run | Start | Plays of the line |
| --- | --- | --- |
| `base-snd` | owner's Slot33, installed pack, idle 44 s | 29, every 1.55 s, `flags=1` (effect site) |
| `fresh-base` | fresh level, installed pack, Rynn placed in the room, then in the box | 22, every 1.55 s, from when Rynn reached the room |
| `fresh-fix` | the same with the fixed pack | 1, `flags=4` (camera), when Rynn entered the box (`f_box.png`) |
| `fboxsave-fix` | fixed pack, box, F5 | 1 |

## Fix

formats `ootfclass.ts`: engine 6 (Looping/Triggered Sound) is added to `PC_DEFAULTS_RFL`, so a name-mapped sound
object gets the PC class defaults that differ from the PS2 class's (`convert.ts` keepDefaults, by field name, scalar
fields only). Test: `test/ootfpcdefaults.test.ts` (Play Mode 3 and Location 2 written onto the object).

The conversion report (`PC class defaults kept`) changes only these lines against the installed pack:

* Grimstone Mines: `Sound Trigger.Play Mode 3 (PS2 1) x2`, `Sound Trigger.Location 2 (PS2 0) x2` (2676, 2681);
* Grotto (x1) and Succubus Lair (x2): `Triggered Sound.Location 2 (PS2 0)`: these lines now play at the camera as on
  the PC;
* Intro, Wartok Canyons (x22) and the multiplayer maps: `IntHiGusts_1.Location 0 (PS2 2)`, `Average Period (sec) 11
  (PS2 13)`: the wind gusts now play at their own places, every 11 s, as on the PC. Not listened to.

The pack was converted into a private work folder (`extras.py ootf --source build/ootf/cab_disc --work
build/review/crusher/ootf --play dist/DrakanPC --force`); `save build 493b53de681b8791 kept`, save revision unchanged.
It was **not installed**: the installed pack and `build/ootf/mods` are unchanged; the next pack rebuild picks the fix up.

## The owner's save does not recover by itself

The saved record of 2676 (record 441, class word `0x903f8`) carries the object's own parameter list from the pack that
wrote it (only `Sounds` = 65537; record +0x60..+0x68 = count 1, `0x10001`, `0x3026b`), and its entity flags keep the
"active" bit (+8 `0x18001060`; a fresh object is `0x18001040`). Play Mode is read from that list and falls back to the
class default, 1. With the fixed pack the owner's save still repeated the line 29 times (`fix-snd`). Clearing the
instance's "on" word (+0xc0, instance `+0x38`) did not help (`pc0-fix`); writing 3 at +0x60 broke the load (that word
is the sound count).

Repair (`scratch/saveclass.mts`): the two saved Sound Trigger records (441 at x 189568 and 398 at x 223584, object 2681)
get class 2220 of the same database, the disc's `Sound FX` (LEVEL1ON, engine 6, the same 13 fields; Play Mode 3,
Location 2, only "Message To Send when Sound Ends" 1 differs, and neither object has links). Their `Sounds` parameter
stays. Runs `repair-fix` (fixed pack) and `repair-inst` (installed pack): no play of either line in 60 s, the save loads
and plays on (`b00.png`, `b02.png`). Detector 2674 is gone from this save (pair slot `0xffffffff`: it fired once and
removed itself), so this line does not come back; detector 2680 is still untouched, so the second line plays once when
Rynn reaches it. The repaired copy is `build/review/crusher/card_fx/BESCES-50006Slot33`; it was not copied into the
owner's card.

## Not verified, or open

* Other players' Grimstone saves written with the old pack keep repeating until repaired the same way; no save
  upgrade rule does it automatically (the class remap in `drakan_save_guard.cpp` is tied to old pack builds).
* The second line (2681) was not heard in a run; that it plays once at the camera is inferred from the
  same class and parameters.
* The gust and Triggered Sound location changes in other levels were not played.
* The PC game was not run.

## Follow-up: old saves are repaired on load (same day)

The owner's quicksave (Slot33 of 06:29) still repeated the line with the fixed pack, as found above. Instead of patching
the one file, the repair became a save revision rule, so every Grimstone save of an older pack is upgraded when it loads:

* runtime `hle/SaveUpgrade` kind `ReclassObjects`, manifest `save_reclassed_objects = ["<rev> | <level> | <uid> |
  <class hex> <class hex>"]`: the record a pair names for the uid, when its class id is the old one, gets the new class
  (same database); wired in `ModPack.cpp` and `drakan_save_guard.cpp` (`N object(s) reclassed` in the `[saves]` line).
  Test: `save_upgrade_test` (reclassed record keeps its bytes; another class, an untouched uid and a spawned record of
  the same class are left alone; a second upgrade changes nothing).
* formats: `convert.ts` reports the objects given PC class defaults (`pcDefaultObjects`); the pipeline takes the sound
  objects among them whose Play Mode changed and picks a class of the same database, engine and fields whose defaults
  are the PC values (`saverevisions.ts` `reclassTarget`, fewest other differences). Location or period changes
  (Grotto, Succubus Lair, the gusts) only move or pace a sound and get no rule.
* Pack: `save revision 5 (new)`, `5 | OotF 04 - Grimstone Mines | 2676 | 3f8 8ac` and `... | 2681 | 3f8 8ac` (class
  1016 `Sound Trigger` -> 2220 `Sound FX`, the hand repair above); save build `493b53de681b8791` kept.
* Run `save-reclass` (owner's Slot33, new exe and pack, `DRAKAN_SND_DBG=1`, idle 45 s at the crusher): `upgraded on
  load: ... 2 object(s) reclassed`, the original archived in the run's `save-backups`, 0 plays of `3026b` (base-snd: 29
  in 44 s), the level plays on (`build/review/crusher-save/runs/save-reclass/`).
