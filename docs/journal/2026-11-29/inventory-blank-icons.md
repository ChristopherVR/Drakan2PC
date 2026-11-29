# Tab screen: "sometimes the inventory doesn't load the images" (fixed: unpadded long bow display list)

Report (owner, OotF 04 - Grimstone Mines, modern Tab screen): on some opens every item picture is blank (grid, Equipped
row, quick inventory, details panel) and Rynn's preview is dark; text, bars, counts and marks are drawn; closing and
reopening shows them again. Runs, recipes, card copies, tools and contact sheets: `build/review/inventory-icons/` (not
committed; `runs/` = first session, `runs2/` = diagnosis, `runs3/` = after the fix).

## 1. How the pictures are made

The modern screen has no item textures of its own. Every item picture and Rynn's preview are crops of the overlay's
copy of the presented game frame (`drakan_settings_tab.cpp` icon source, `GameUiRenderer::image` / `backdrop`): the
EE places the native 8 x 3 grid under the host grid and the world crop puts Rynn under the preview column
(`drakan_tab_screen.inl` `tabPlaceGrid`, `tabCaptureGrid`, `tabWorldCrop`). So blank icons plus a dark Rynn mean the
native frame under the overlay did not contain the 3D item meshes or the world at that time; the 2D host UI is
independent of it, which is exactly the reported picture.

## 2. Reproduction

`play_run.py --save-ootf <copy of the owner's Slot 33> --env DRAKAN_GAME=d1 --exe <private copy of dist>`, recipe
`recipes/many.txt` (12 Tab open / close cycles with gaps of 60 ms to 2 s, window shots 350 ms and 1.5 s after each
open). `DRAKAN_DEBUG_TAB_PEEK=1` (host screen draws nothing) shows the native frame: in the failing sessions it is a
screen of huge flat or smoothly shaded polygons (magenta / blue / lime, green / purple, white / black), the same
layout in every run, with the 2D sprites (tab glow, details text, cell fills) still on top. The same happens with
`DRAKAN_INVENTORY_SCREEN=native`. A rarer second form: from one open on the world stays black for the rest of the run
with a flood of `[VU1 reserved lower]` lines. Before the fix every one of about 20 runs had at least one failing open.

## 3. Bisection (all failed, so not the cause)

`PS2X_VU1_THREAD=0`, `DRAKAN_VU_AOT=0`, `GSR_DRAW_STATE_CACHE=0`, `GSR_GPU_COPY=0`, `DRAKAN_HEAP_EXTEND=0`,
`DRAKAN_MODEL_CACHE_MB=64` (`runs2/vuthr0*`, `aot0*`, `dsc0*`, `gc0*`, `he0*`, `mc64*`). The first session's notes
(world camera, screen state, STCYCL / STMOD) also stand.

## 4. Cause

* Draw log of every inventory session (`GSR_INVENTORY_DRAWLOG=0`, new `GSR_INVENTORY_DRAWLOG_EVERY=10`,
  `GSR_DRAWLOGV=1000`, `runs2/ev*`, `vv*`): the failing frames contain inventory-page draws (`world=0 inventory=1`,
  624 vertices, flags 0x031) whose vertices are raw model data, not VU output: Q 0, fog 0, XYZ2 Z = float bit patterns,
  bounding box -1792..2236 on a 512 frame. They cover the screen; everything below them is fine.
* VU1 ring capture (`DRAKAN_VU_RING` with the GS trigger extended to such vertices, `runs2/ring1-ring.bin`, replay
  `vu1ref_ringscan ... -raw`): the bad packets come from a batch (flags `0x14`) whose set-up MSCAL is followed directly
  by index-list MSCNTs (pc 0x1018): the vertex pass (MSCNT 0x0e70) never ran, and the VIF wrote that batch's vertex data
  to quadwords 28-207, 344-509 and 635-890 instead of 66.., 291.., 516.. (`ringwrites.py`): the VIF1 stream was parsed
  out of step.
* `PS2X_VIF_REGLOG=1` (`runs2/rl1`, `rl2`): in the failing runs MPG codes `4a057120`, `4a0ac000`, `4a334000` and an
  `UNPACK NUM=0` appear in a level. The trace before the first: `UNPACK 788e0042` (V3-32, 142 vertices to VU 66) whose
  data is a REF of 107 quadwords; 142 x 12 = 1704 bytes, so the last 8 bytes of the 107th quadword are parsed as VIF
  commands. They held `4a057120 437f0000`: stale heap words after the vertex buffer (`fa5450`), different in every
  allocation, hence one open in a few and a different picture each time. An MPG there overwrites microcode (the black
  world form), other codes swallow or misplace the next UNPACKs (the huge polygons).
* 142 vertices, one group: LongBow_Wooden (RESOURES 0x148b, the model of every OotF bow, two of them in the owner's
  grid). Since 2026-11-28 ([bow shadow](../2026-11-28/bow-shadow.md)) the converter adds a 0x0211 strip display list
  to it and keeps 0x0203 / 0x0208 byte for byte. On the disc every model with a list has its vertex total padded to a
  multiple of 4 with zero vertices (`level-format.md` 0x0211): those zero words are what the engine's whole-quadword
  sends deliver to the VIF after a group, VIF NOPs. Without the pad the inventory (which draws the bows through the new
  list) fed heap garbage into the VIF. The `lit-after` VU1 error run of the bow shadow work was the same bug.

## 5. Fix

* formats `598db34` (`ootfdisplaylist.ts` `heldItemRecords`, `ootfpipeline.ts`): when the converter adds the list it
  also pads 0x0203 (positions and normals) and the 0x0208 vertex total / LOD vertex count to a multiple of 4 with zero,
  unweighted vertices; the skeleton is rewritten only when the encoder reproduces the disc record exactly. The bow
  keeps its shadow. Convert log: `held weapon model 5259: strip display list added for the character shadow (2 zero
  pad vertices)`, `save build 493b53de681b8791 kept`. Tests: `ootfdisplaylist.test.ts` `heldItemRecords`.
* Tab screen crop defects found on the way (`drakan_settings_tab.cpp`, `drakan_tab_screen.inl`): a new session starts
  from the current grid / map capture serial instead of 0, so the previous session's cells are not cropped for its
  first 0.3 s; `tabCaptureGrid` publishes cells only while the grid is placed under the host grid (`g_tabGrid.moved`).
* Diagnostics kept: the per-session inventory draw log and `_EVERY`, the renderer frame in the window screenshot line,
  the GS VU trigger on untransformed vertices, `PS2X_VIF_REGLOG` reporting `UNPACK NUM=0`, `vu1ref_ringscan -raw`
  (`env-flags.md`).

## 6. Verification

Private copy of `dist` with the fixed exe and the reconverted pack, owner's settings, `recipes/many.txt`, all with
`PS2X_VIF_REGLOG=1` and the draw log every 10th inventory frame:

| Runs | Screen | Opens | Logged inventory frames | Raw-vertex draws | Stray VIF codes | `VU1 reserved` | Shots flagged |
| --- | --- | --- | --- | --- | --- | --- | --- |
| before: `runs2/ev1-3`, `rl1-2`, `tr1-2`, `mc64a-c` | native / modern | about 90 | 1032 | in 10 of 10 runs (132 frames) | MPG / NUM=0 in `rl1`, `rl2` | several runs | most runs |
| after: `runs3/fix-m1`, `fix-m2`, `fix-m3` | modern | 30 | 326 | 0 | 0 | 0 | 0 |
| after: `runs3/fix-n1`, `fix-n2` | native | 16 | 178 | 0 | 0 | 0 | 0 |
| after: `runs3/fix-p1` | modern, peek | 10 | 113 | 0 | 0 | 0 | 0 |

Contact sheets: before `runs2/base1-sheet.png` (peek), `runs2/ev1-sheet.png` (native); after
`runs3/fix-m1-sheet.png`, `fix-m2-sheet.png`, `fix-m3-sheet.png` (every open shows the item pictures and Rynn),
`fix-n1-sheet.png`, `fix-n2-sheet.png`, `fix-p1-sheet.png`.

## Open

* The engine reads the pad bytes of every group load; any other converted model with a list must keep the disc's pad
  rule (the converter's own `withDisplayList` path always did). A pack converted before formats `598db34` keeps the
  bug until it is converted again.
* Not checked in a native Drakan 2 level (the disc's LongBow_Wooden has no list there, so it cannot happen).
