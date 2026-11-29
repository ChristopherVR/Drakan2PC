# Objectives on the modern map and pause menu (2026-11-29)

Owner report: "the map and main menu in the modern UI don't articulate the objective(s)." Reference updates:
`docs/reference/mouse-menus.md` (M map "Objectives", pause "Status strip") and `docs/reference/modding.md` ("Level
objectives"). Private runs, cards and RAM dumps are under `build/objectives/` (not committed).

## What was wrong

Baseline captures with the owner's saves and `drakan.ini` (private copy of `dist/DrakanPC`):

* **Drakan 2, Catacombs quicksave** (`build/objectives/runs/obj-base-d2`): both screens listed the journal in table
  order, so the first line was "Find Lady Myschala at the palace in Surdana." (a Surdana entry the game never closes)
  and the pause strip showed the first three open entries with "+3 more in the journal". Nothing said which one
  mattered in the Catacombs.
* **Order of the Flame, Grimstone Mines quicksave** (`obj-base-ootf`): the pause strip said "No open objectives." and
  the map listed only "Find Grimstone Mine" and "Find Troll Gate", both struck through (Wartok Canyons records).

## Where objective text comes from

* **Drakan 2**: the quest table (`QuestEntry`, `gameui/Reader.cpp readQuests`): System.ODB quest classes with System.XDB
  journal sentences and map captions. RAM dump of the Catacombs save (`build/objectives/runs/dump-d2/ram_pause.ram`):
  10 records, in the order they were given (record 5 "...in the Shadowmire." done, record 6 the Shadowmire follow-up,
  record 9 "Investigate the evil in the Brotherhood of the Eternal Word's catacombs." newest). Region of every
  record is Surdana or Shadowmire; none is the Catacombs region (2), so the region cannot pick the current one.
* **Order of the Flame**: the PC game has **no objective text**. Its map triggers (engine class 104) carry only class
  names ("Map - Find Hider", "Map Trigger Find Troll Gate", "Find Rimril", "Map Trigger : Get Arokh"; Ruined Village,
  Grotto, Alwarren and Rift Crystal only generic "Map Trigger" / "Map Object"), and the "Mission Bitmap" sheets of
  `Dragon.rrc` (type 0x40, set base + 5 / + 6) are pictograms, not lettering. The converter turns named triggers into
  quest records named after the class (`Find Hider`). In the Grimstone dump all three records are status 2: an OotF
  record appears when Rynn reaches its trigger, already completed. So there is nothing that says what to do next.

## What was built

* `gameui/Objectives.h`: authored objectives per level title (`objective` / `optional` lines, `done = <record>` strikes
  it when that record is completed, `after = <record>` shows it only then), `gatherObjectives` merges them with the
  journal and picks the **current objective**: the first open authored main objective; else the newest open journal
  entry that names the location; else the newest open main entry; else the newest open optional one.
* Sources (`drakan_level_objectives`): a pack's `story/objectives.ini` (`ModManager::objectiveFiles`, current
  campaign's pack first), else the built-in Order of the Flame table `runtime/gameui/data/ootf-objectives.ini`
  (compiled in by CMake). The table is written for this port from the level data (trigger names, object names such as
  "Island Portal", "Dragon Lair"); no game text is copied. Looked up by the level title (path stem of `ctx+0x98`) when
  the map or pause screen binds, carried in `Snapshot::authored`.
* Map panel: a **Current Objective** card under the location (ember bar and glow, heading font, up to three lines,
  "Optional" tag), the focus starts on that objective's row (ember bar in the list); an authored objective linked to
  a record takes over its marker pin and ring, and the record is not listed again (nor as a place).
* Pause strip: "Current Objective" leads in the heading size with the ember bar, "Other Objectives" below in the body
  size, "+N more on the map". All done: "All known objectives are complete."
* New menu strings in all five languages (`MenuText.cpp`); the map's section headings are now translated too.

## Verified (owner saves, owner `drakan.ini`, private dist copy)

* Drakan 2 Catacombs: current objective "Investigate the evil in the Brotherhood of the Eternal Word's catacombs."
  (Optional) on both screens, the rest listed below (`build/objectives/runs/v2-d2/o_pause.png`, `o_map.png`).
* Order of the Flame Grimstone Mines: "Destroy the crystal power generator." (shown because "Find Hider" is done);
  the map lists "Find Hider in the Grimstone Mines." struck with the Hider marker pin (`v2-ootf/o_pause.png`,
  `o_map.png`). Ruined Village new game: `v2-ootf-new`.
* Tests: `gameui_screens_test` (ini parsing and the built-in table, current-objective rules, map card and focus, pause
  strip), `mod_test` (`story/objectives.ini` from enabled packs only).

## Open

* The OotF sentences are best guesses from the level data; a level without named triggers (Ruined Village, Grotto,
  Alwarren, Rift World) cannot strike its objectives, they stay open until the level ends. Order of the Islands
  objectives after "Find Rimril" is a guess.
* The converter does not write `story/objectives.ini` yet; it could copy the built-in table into the pack (and the
  editor could author it per level). The text is English only.
* The Tab screen's Journal page still lists the raw records (OotF: "Find Troll Gate").
* Drakan 2's "Find Lady Myschala" stays open in the journal after it is done (the game's own record); it is listed,
  not chosen as current outside Surdana.
