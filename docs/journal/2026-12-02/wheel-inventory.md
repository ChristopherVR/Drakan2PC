# Mouse wheel in the modern inventory (2026-12-02)

Report: the mouse wheel switched Arokh's breath in play but no longer turned the inventory. The owner runs
`[general] inventory_screen = modern` (the Russian UI build), so Tab opens the host-drawn screen rather than the native
one. `InventoryScreen::applyInput` consumed the wheel only on the Journal page (it walked the entries); every other page
ignored it, while the native screen had always turned sections on the wheel. The breath path (`WHEELUP/DOWN =
ACT:0x114/0x115`) is unchanged and still belongs to gameplay; in a menu the `[menu_bindings]` layer has no wheel bindings.

## Change

* `runtime/gameui/src/Screen.cpp`: outside the Journal, the wheel presses `PagePrev` (up) / `PageNext` (down), the same
  path as Q / E and the pad's L1 / R1, so the modern pages turn like the original sections. The Journal keeps its list
  walk.
* `runtime/gameui/src/StripScreen.cpp`: the I strip has no pages or filters, so the wheel walks the grid (up / down).
* `HostScreenEvent::Wheel`: scripted runs now queue the wheel for host-drawn screens (`drakan_settings_screen_input.cpp`),
  which makes the harness able to cover these paths. Real input was already read from `io.MouseWheel`.

## Verification

* `gameui_test`: new `testScreenWheelPages` (down -> Character, up -> Inventory, Journal stays on its page); 404 checks,
  0 failed. `gameui_screens_test` (strip wheel walks the grid): 409 checks, 0 failed.
* `input_test` 3915 checks and `inventory_views_test` 50 checks pass.
* Harness, owner's Slot33 quicksave, `inventory_screen = modern`, `D:\Games\DrakanPC\drakan.exe`:
  `build/harness/wheel-inv-after-update2` -- `wheel -1` switched Инвентарь -> Персонаж, `wheel 1` returned to
  Инвентарь (`wheel_down.png`, `wheel_up.png`), after merging `origin/main` v0.1.63. The I strip was checked
  separately (`build/harness/wheel-strip-fixed`); its grid focus starts on the edge cell, so the page did not visibly
  move in the shots, and the unit test covers the walk.

Follow-up: the Quick Inventory bar opened by Q is a separate screen; upstream fixed it in `bab984f1` (issue #32,
`quick-inventory-wheel.md`). The owner's build was updated to v0.1.63 and the bar RAM index moved `0 -> 1 -> 0 -> 1`
with `wheel -1`, `wheel 1` and a second Q (`build/harness/quickbar-ram-upstream2`).
