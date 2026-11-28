# Issue #18: controller layout in the modern menus, input display

Two requests from the reporter's latest comment on issue #18 (controller feedback).

## "With the modern pause menu you do not have the option to actually see the controller layout anymore"

The native Options > Controller screen (screen 10, `docs/reference/ui-prompts.md` section 1.2) draws the PS2 pad
outline with leader lines and the scheme's labels per button (INTERFCE.XDB ids 7..28), with a Rynn / Arokh switch.
The modern pause and title menus open one Options screen instead (`PauseConfig::unifiedOptions`): the PC settings
pages with the game's Control scheme, Vibration and Reverse pitch folded into Controls. The native screen is entered
hidden, so its diagram was never visible there. The F1 overlay had a controller view (`SettingsMenu::drawControllerView`),
the modern pages had nothing.

Now the Controls page carries the layout right under "Game controller":

- "Controller layout (scheme A)": left stick, right stick, D-pad, Triangle, Cross, Square, Circle, L1, R1, R2, L2, R3,
  Select, Start, each with what it does on foot and, when different, on Arokh (scheme A: Triangle "Jump (Arokh:
  Climb)", Cross "Crouch (Arokh: Dive)", L1 "Call Arokh / Use (Arokh: Previous breath / item)", R1 "Quick Inventory
  (Arokh: Attack)"). Stick wording follows the disc's labels ("Turn / move", "Pitch / free look"; scheme C or the
  port's twin-stick layout: "Move / strafe", "Turn / look").
- "Gamepad extras", only the ones that are on and only with a gamepad: L3 crouch, Hold L2 + Left stick + the
  scheme's Attack button (directional attack modifier: Rynn stands, the stick works as the D-pad), Hold the scheme's
  Quick Inventory button + Right stick (browse quick items; release uses the highlighted item).

The data comes from the same tables as the overlay's view: `dsettings::padLayout` / `padButtonFor` in
`settings/Bindings.h` over `padCommand` / `commandLabel` (the scheme tables 0x511ed8 / 0x511ee8); `padButtonName`
moved there from `Menu.cpp`. The rows are focusable Info rows (`SettingRow::focusable`), so a pad can scroll through
them. Changing Control scheme on the same page updates the list: `ModernSettings::schema()` rebuilds when the
published `controllerScheme()` changes.

Verified: `settings_schema_test` (`testControllerLayout`: scheme A and C labels, the extras' button names, extras
off, the rebuild on a scheme change) and `gameui_settings_test` "focusable_info"; the full runtime ctest. Not checked
in the running game (no harness run).

The phase 2 host Controller page (`PausePage::Controller`, used only without the PC schema) did not get a layout
view; with the schema (every normal run) the unified Controls page above replaces it.

## "As a debug tool do you record button presses?"

Debug menu page 11, "Input Display" (the dead "Print Lines" row, renamed by the port). Enter toggles a small overlay at
the bottom right: a pad diagram with the pressed buttons lit, both sticks with their position (the ring lights on
L3 / R3) and a line with the held keys, mouse buttons and wheel. It is a HUD layer (`HudSlot::InputDisplay`), drawn into
the presented frame, so OBS / Game Bar window recordings show it; it stays up in menus. `[general] input_display = 1`
or `DRAKAN_INPUT_DISPLAY=1` turns it on at start-up. Details: `docs/reference/debug-menu.md`.

Verified: the game build compiles; the overlay itself was not looked at in a running game.
