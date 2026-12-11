# Arokh target lock on PAL and USA

Both discs store the lock bit in Arokh's flags at `+0x90`, the target reference at `+0x4da` and the camera
lock bit at camera offset `+0x48`. Their native unlock, sight ray, and collision-filter entry points have
different addresses. The profile validates the entry points and the current view-layer address. The
watchdog runs at the native input boundary and resets on level loads and save restores.

The Windows replay flew through stock Ravenshold at a fixed 60 Hz world rate. R2 acquired actor 624
(class `0x10025`) on each disc. Guest memory showed the target reference, Arokh's lock bit and the
camera lock bit set. The watchdog reported the target in sight. F5 saved the mounted state. After F8
restored the quicksave, each watchdog logged a mount release. The next guest snapshot showed
target reference zero and both lock bits clear, with Arokh still under control.

The local replay recipe is `build/parity-dragon-lock-low-route.txt`. The evidence from the updated
Windows builds is in `build/harness/pal-dragon-lock-verified-level` and
`build/harness/usa-dragon-lock-low-route`. Both generated disc profiles and the watchdog passed
their focused CTest checks.

The [parity tracker](../../reference/regions.md) still calls for live terrain and range release, dismount
release, portable replays and the campaign-specific Rift targeting hooks.

## Mounted breath selection

Separate private Ravenshold quicksaves from each Windows edition were given two additional native breath
records for this replay. Both games restored Fire, Sonic and Ice into Arokh's native list. The wheel selected
Fire, Sonic, Ice, Sonic and Fire in order. The longer firing replay spawned the actual Sonic and Ice
projectiles on each edition. All four runs exited through the script. Their logs and snapshots are in
`{pal,usa}-win-three-breath-wheel` and `{pal,usa}-win-three-breath-landing`. Holding descend lowered Arokh
over water on both discs. Landing on dry ground remains to verify.
