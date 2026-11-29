# Arokh: the mouse could not turn him while a target was locked

Owner report (Order of the Flame, `DRAKAN_GAME=d1`, mouse and keyboard): "There are cases where we can mount Arokh and
the camera movement is locked in place, we can't use the mouse to turn with him."

Setup: private copy of `dist/DrakanPC` (`build/ootf-run/play-arokhcam`, the owner's `drakan.ini` and
`drakan_input.ini` unchanged: `look_mode = direct`, `dragon_mode = mouse`, `sensitivity_x = 0.002`), the owner's
Grimstone Mines quicksave (`build/review/gate/card_q`, Rynn on Arokh), `DRAKAN_DRAGON_TRACE=1`. Recipes are in
`build/ootf-run/arokhcam-recipes/`. A probe is `mouse 20 0 30` (600 counts, 1.2 rad when nothing interferes); the yaw is
`atan2(m[2], m[0])` of the controlled actor in the RAM dumps.

## Cases that turned normally

All of these gave the full 1.2 rad per probe, with `own=1` in every trace line:

* hovering after the load (`arokhcam-base`), long free flight with climbs and dives (`arokhcam-fly`, 6199 ticks);
* after V (view toggle), Tab, the pause menu, Q, breath held, right button held, F8 quick load (`arokhcam-multi`,
  `arokhcam-multi2`);
* landed, dismounted with Cross, walked back into him and remounted (`live-drive/arokhcam-remount`), and the same after
  calling him with E (`live-drive/arokhcam-call`); on the ground (camera mode 6) with W held as well.

F (Toggle Targeting) while flying also turned normally in the first test, because no creature was in range.

## The failing case: a target lock

With a creature in range (Arokh placed 3000 units from a Grimstone creature, class `0x10031`), F or the middle mouse
button (both R2 = Toggle Targeting `0x400b` on Arokh scheme A) locks him onto it. The trace shows the lock as player
flags `+0x90` bit `0x4000` (`f90=844000`) and camera flags `0x10000`. `steerDragon` still turns him by 0.04 rad per
tick, but his controller turns him back toward the target on the next tick and the view stays on the target.

`arokhcam-lock-before` (old exe, recipe `lock.txt`):

| Probe | Expected | Measured |
| --- | --- | --- |
| F lock, 600 counts right | -1.2 rad | -0.028 rad (-2.4074 to -2.4359) |
| still locked, 600 counts left | +1.2 rad | +0.151 rad, pulled back |
| middle click (toggles the lock off), 600 counts right | -1.2 rad | -1.115 rad |

The lock is a native toggle and stays until the button is pressed again. Pressing F or the wheel by accident (the wheel
also cycles the breaths) leaves the player with a "locked" camera and no visible reason. Breath alone does not lock
(`arokhcam-breath`: no `0x4000` while firing at the creature).

## Fix (reverted the same day)

The owner did not want the lock's behaviour changed; the auto-release below was reverted (commit after
`21b2e42a`). Their actual report: the lock was not shown on screen, and it was still active after a dismount and remount.
Those two questions are followed up in `arokh-target-lock-indicator.md`.


`runtime/input`: `DragonLockBreak` (`input/DragonSteer.h`, unit tested in `dragon_steer_tests.cpp`) and its use in
`InputModule::steerDragon`. In `dragon_mode = mouse`, once the mouse has asked for 0.05 rad (yaw plus pitch) while bit
`0x4000` is set, the module taps the live scheme's Toggle Targeting button (`nativePadButton(0x400b)`, 2 samples).
Using the game's own button keeps every native target and camera state consistent. It then waits 45 input frames for
the flag to clear before it may tap again, so a slow response cannot toggle the lock back on. A lock without mouse
motion is left alone. Each release logs `[dragon] f=<n> mouse turn releases the target lock (button <mask>)`.

## Verification (of the reverted fix)

Exe from `Build-LocalGame.ps1 -Incremental` (dist refreshed, copied into the private folder), same recipe,
`arokhcam-lock-after`:

| Probe | Before | After |
| --- | --- | --- |
| F lock, 600 counts right | -0.028 rad | -1.109 rad (-2.4073 to 2.7674) |
| 600 counts left | +0.151 rad | +1.106 rad |
| middle-click lock, 600 counts right | (it unlocked) | -1.107 rad (-2.4483 to 2.7415) |

The about 0.09 rad short of 1.2 is the tick or two before the lock clears. Both locks were released
(`f=5880`, `f=6280`). Without a lock nothing changes: `arokhcam-base-after` gave 1.2 rad per probe and no release line.

Images: `build/harness/arokhcam-lock-after/lock_before_after.png` (top: old exe, locked, after the probe still on the
target, after the unlocking middle click; bottom: new exe, locked, after the probe turned with the lock gone, after the
middle-click lock and the probe). Full shots are in `build/harness/arokhcam-lock-before/` and `.../arokhcam-lock-after/`.

## Open

* The probes are scripted counts on a hovering Arokh. The fix was not tried with a real mouse in a fight, or with a pad
  (a deflected right stick keeps the native look, and with it the lock).
* Lock-on with `dragon_mode = stick` is unchanged: the right stick path is the native one.
* Whether other "locked camera" cases exist was not settled; none of the other states tried showed one.
