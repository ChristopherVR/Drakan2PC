# Tab screen: "sometimes the inventory doesn't load the images" (cause found outside the Tab screen, not fixed)

Report (owner, OotF 04 - Grimstone Mines, modern Tab screen): on some opens every item picture is blank (grid, Equipped
row, quick inventory, details panel) and Rynn's preview is dark; text, bars, counts and marks are drawn; closing and
reopening shows them again. Runs, recipes, card copies and contact sheets: `build/review/inventory-icons/` (not
committed).

## 1. How the pictures are made

The modern screen has no item textures of its own. Every item picture and Rynn's preview are crops of the overlay's
copy of the presented game frame (`drakan_settings_tab.cpp` icon source, `GameUiRenderer::image` / `backdrop`): the
EE places the native 8 x 3 grid under the host grid and the world crop puts Rynn under the preview column
(`drakan_tab_screen.inl` `tabPlaceGrid`, `tabCaptureGrid`, `tabWorldCrop`). So blank icons plus a dark Rynn mean the
native frame under the overlay did not contain the 3D item meshes or the world at that time; the 2D host UI is
independent of it, which is exactly the reported picture.

## 2. Reproduction

`play_run.py --save-ootf <copy of the owner's Slot 33> --env DRAKAN_GAME=d1`, the `dist` exe and `drakan.ini`, recipe
`recipes/many.txt` (12 Tab open / close cycles with gaps of 60 ms to 2 s, window shots 350 ms and 1.5 s after each
open). Three runs: the owner's picture in `ii-many3` (sessions 2 and 3), pale grey crops in `ii-before1` and
`ii-many2`, magenta / lavender crops in `ii-many2`, black world in `ii-many1`. Roughly one open in five to ten.

`DRAKAN_DEBUG_TAB_PEEK=1` (host screen draws nothing, the shot is the native frame): in the failing sessions the native
frame is not the inventory at all but a screen of huge flat-shaded polygons (green / purple, or magenta / blue / lime,
or white / black), the same layout every time, with lens-flare sprites; no grid, no black fill, no Rynn
(`ii-peek1`, `ii-peek2`, `ii-peek4`). The next open is normal again.

## 3. Not the modern Tab screen

`DRAKAN_INVENTORY_SCREEN=native` (no host screen is ever bound, 0 `host screen ... bound` lines): the same garbage
frames appear on the game's own Tab screen, page art and 3D items gone, the 2D details text still drawn
(`ii-native1` k01, k02, k06; `ii-native2` k03 to k06, k09, k10). So the cause is in the native 3D path during an
inventory session, not in the Tab screen's crop logic.

Checked and ruled out in failing sessions (RAM dumps `ii-dump1`, `ii-dump2`, native screen):

* world camera (`ctx+0x4b4 -> +0xfc -> +0x10`): zoom `+0x70 / +0x74 / +0x78`, camera object position and 3 x 3,
  world view matrix `0x4dad58`: the same as in good sessions;
* inventory screen `+0x158 .. +0x168` and the crop globals `0x4fb604 / 0x4fb608`: ordinary values (open or close
  animation in progress);
* VIF1 stream: `PS2X_VIF_REGLOG` reports no new `STCYCL` / `STMOD` after boot in a run with four failing sessions
  (`ii-vif2`), so this is not the out-of-step VIF parse of `2026-11-07/vu1-reserved-lower.md`;
* `[VU1 reserved lower]` appeared in only one run (`ii-many1`, from the open of session 11 on, the world stayed black
  after the close); the owner's log has none, so that is a second, rarer failure.
* The owner's settings: DLSS off, ray effects off, D3D11, internal scale 5.

The failing sessions also run the EE at 10 to 17 fps (good ones 60+), consistent with the renderer drawing very large
polygons. Where the garbage comes from (the GS renderer's handling of the inventory's world / page draws, or the VU1
stage on the GPU vertex-program path) is open.

## 4. Smaller defects seen in the Tab screen crop logic (not the reported bug)

* `tabDraw` resets `ui.gridSerial` to 0 on a new session while `Shared::grid.serial` keeps the previous session's
  count, so the first 0.3 s of an open crop the previous session's cells.
* `tabCaptureGrid` publishes cells whenever the grid is drawn on section 0, also before the grid was placed under the
  host grid (`g_tabGrid.moved` false), so a slow first frame can crop unplaced content.

Neither makes a whole session blank; left as they are until the native cause is fixed, since crops of a broken frame
cannot be repaired on the overlay side.

## 5. Next steps

* Narrow the native failure with `GSR_INVENTORY_DRAWLOG` (draw log of the inventory's first frames) in a failing
  session versus a good one, and with the GPU vertex program off for the world, to tell renderer from VU stage.
* Check whether original Drakan 2 levels fail the same way (a D2 attempt from the owner's mc0 Slot 33 did not reach
  gameplay in the harness).
