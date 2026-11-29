# Arokh's target lock: why it was not seen, and whether it survives a dismount

Follow-up to `arokh-target-lock-mouse.md` (that auto-release was reverted: the owner wants the native lock unchanged).
Owner's questions: (A) the lock was not shown on screen, and prior to dismounting nobody looked locked; (B) after a
dismount and remount Arokh was still locked.

Setup as before: private copy `build/ootf-run/play-arokhcam` with the owner's `drakan.ini` / `drakan_input.ini`, the
owner's Grimstone quicksave `build/review/gate/card_q`, `DRAKAN_DRAGON_TRACE=1`. The exe was rebuilt after the revert
(`dist/DrakanPC`, no DragonLockBreak string in it). Recipes: `build/ootf-run/arokhcam-recipes/`. RAM fields are read with
a scratch reader over the dumps: Arokh's and Rynn's data (`handle +0xfc -> +0x10`), flags `+0x90`, target slot
`+0x4da` (1-based slot of the registry `ctx+0x7c`), camera flags `+0x48`.

## Where the lock lives

* Toggle Targeting is command `0x400b` (R2 on scheme A: `F` and the middle mouse button in the owner's
  `drakan_input.ini`; the wheel's turns send `0x4034` / `0x4035`, its click is R2).
  `Game_OnInputCommand` (`0x23ce18`, case `0x400b`) calls `0x45ef50(player, !(flags90 bit 14), 1)`.
* The lock is on the **controlled actor's data**: `+0x90` bit `0x4000` and the target slot `+0x4da`. On Arokh it is
  Arokh's data, not Rynn's (Rynn read `f90=1062000, t=0` throughout). The camera mirrors it with flag `0x10000`.
* With no creature in range F does nothing (no bit, `arokhcam-multi`, creatures 31000 units away); 3000 to 5400 units
  away it locks (`arokhcam-lock-before`, target class `0x10031`, slot 128).
* Controller A (`0x271e18`, `analysis/input/00271e18_Controller_Update_A.c` around line 593) drops the target only
  when the slot is beyond the registry count or the registry entry is empty. No distance or line-of-sight test was
  found there, and in play the lock held at any distance.

## A: why nobody looked locked

The native indicator is a ring of coloured arcs drawn around the target in the world (seen yellow on a creature at 75 health and red at 10). It is drawn in the port: `arokhcam-kill/kill_grid.png` (k00 to kend: the arcs on the creature,
red at low health). There is no HUD element for the lock; the modern HUD draws none either.

But the lock does not end when the target goes away:

* `arokhcam-kill`: the target fled to 17466 units while being burned and the lock stayed; when it reached low health
  the lock moved by itself to another creature (slot 128 to 127, 8198 units away).
* `live-drive/arokhcam-lockremount2`: locked at 7890 units, then moved 32171 units away into another cave. Still
  locked (`f90=844000`, `t=128`, camera `0x10000`). `b1_moved.png`: rock walls, no creature and no arcs, but the view is
  held toward the hidden creature and the mouse cannot turn him (measured in the first journal: 600 counts gave 0.03
  rad).

So in the caves of Grimstone the locked creature is usually behind rock or far away. The arcs are drawn at the creature,
so the player sees a "stuck" camera and no lock. This is the native rule (it is the recompiled native controller and
command handler; the port has no hook on `0x45ef50` or the lock fields). Not a port bug. A press of the wheel while
changing breath is a likely way to set it without noticing.

Drakan 2 comparison: `arokhcam-d2lock` (Level 4A Ravenshold) placed Arokh 3000 units from a class `0x10031` there, but F
did not lock (no bit); the creature was not a lock candidate at that moment. Not settled for Drakan 2 content.

## B: does the lock survive a dismount?

Not in these runs. `live-drive/arokhcam-lockremount` and `-lockremount2`: locked, moved away, landed with Cross (the lock
stayed through the landing, camera mode 6 with flags `0x10608`), dismounted: at the dismount Arokh read `f90=44200`
(bit `0x4000` still set for that tick, mounted bit gone) and by the next dump `f90=40000`, `t=0`, camera `0x600`. After
walking back into him and remounting: `f90=40000`, `t=0`, camera `0`, no lock. Two dragon functions call the lock
setter `0x45ef50` (`0x27ccc8`, `0x27ef30`); one of them is the likely dismount clear (not traced).

The owner's "still locked after remounting" was not reproduced. What remains possible: a new lock after the remount (the
wheel click again, a creature in range), or a dismount that does not go through the Cross dismount (a scripted or
detector dismount) and skips the clear. Neither was seen.

## No port change

Nothing here is a port bug, so nothing was changed. Options for the owner (each changes or adds to native behaviour):

1. A HUD marker while a lock is on (for example the target's name and distance, or an arrow to an off-screen target),
   drawn by the modern HUD from `+0x90` bit `0x4000` / `+0x4da`. Native behaviour unchanged, only shown.
2. Release the lock when the target is out of sight or beyond the range F locks at.
3. Release the lock on a mouse turn (the reverted fix, `21b2e42a`).
4. Unbind the middle mouse button from R2 on Arokh, so a wheel click while changing breath cannot lock.
