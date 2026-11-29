# Issue 25: skipping the OotF Intro's owl shot freezes the scene

Report (v0.1.44, Order of the Flame, New Game, every intro skipped): after skipping the "owl on the tree" shot the
lighting, water and music go on but the owl, Arokh and the scene's sounds stand still, and Ruined Village comes later
than when the scene is watched. The reporter's log and video (private, `build/review/issue25/`) show no intro movie
(`movies/ootf_intro.mkv` is made on the player's machine and is not part of a release), so the live Intro level played.
In the video the wide owl shot stands for about 35 s after the skip, until the level's exit fires
(`exit ... got its touch message ... taking it`).

## Cause

The PC Intro is three scenes: "Intro 1" (owl face, Psygnosis) and "Intro 2" (Surreal) start the next scene through a
Stomp Player at their end; "Intro 3" (the owl close-up, the perched owl, Arokh's fly-by and the DRAKAN title) ends the
level with a message to the "GUI Builder" (PC engine class 141) at 16.39 s. The converter drops that class and hands
the level over with a level Timer of `INTRO_SECONDS` (41.4 s from the load) instead.

The engine's skip runs a skippable scene to its last action at once (`2026-11-13/ootf-book-skip-and-reload.md`,
section 2). Skipping Intro 1 and 2 still starts the next scene, but skipping Intro 3 only ends the scene: the camera
rests on its last key (the perched owl), the animated actors stop where the skip left them, and the Timer, which knows
nothing of the skip, waits for the rest of its 41.4 s. The Ruined Village Book had the same fault and got the same kind
of fix.

## Fix (formats `7dcc303`)

* `ootfpipeline.ts` `guiEndScenes`: in a level whose exit a Timer fires (and that is not the auto-play Book), every
  converted scene that sends the PC GUI Builder a message gets one more actor, "Level Exit", that sends the hand-over
  exit the Timer's message (`0x1005`, Trigger Message 5) at the PC time of that message. Only "Intro 3" qualifies
  (converter log: `exits OotF 00 - Intro: scene 63 takes the exit at 16.39 s (watched or skipped)`).
* `ootfseq.ts` `EndMessage.time`: an end message can carry the PC time; it is never earlier than the converted scene's
  last action, so it stays the last action a skip runs to. Without it the message would go out at the converted last
  action (13.89 s, the camera), 2.5 s early, since the GUI Builder actor is dropped.
* `ootfcampaign.ts` `ApplyExitsResult.timedExits`: the exits a Timer fires, so the pipeline knows the hand-over's id.
* The Timer stays as a fallback. The runtime already takes a non-touch message to an OotF exit far from the player as
  the exit (`drakan_levelchange.cpp`, as for the Timer), and a second sender cannot fire it twice (`transitionActive`).

No runtime change; the fix ships with the next pack conversion (players regenerate the pack). Save build unchanged
(`save build 493b53de681b8791 kept`).

## Evidence

Private play folder `build/ootf-run/play-issue25` (copy of `dist/DrakanPC` without `movies/` and `textures/`, the
current exe), `DRAKAN_GAME=d1`, 960x540, DLSS off, autopress stopped at the Intro (`--keep-cutscene`). Recipes in
`build/review/issue25/`: `recipe_skip.txt` taps pad Cross every 1.5 s from 2 s to 12.5 s after the New Game loading
screen (the reporter's "skip everything"), `recipe_watch.txt` taps nothing; a shot every second for 60 s. Runs and
contact sheets: `build/ootf-run/issue25/<run>/` and `<run>-sheet.png`. "Before" = the installed pack
(`dist/DrakanPC/mods`), "after" = a full conversion with the fix (`extras.py ootf --work build/review/issue25/ootf`).

| Run | Intro loaded to exit | Notes |
| --- | --- | --- |
| before-skip | 40.8 s | Intro 3 skipped at about 4 s; the perched owl stands frozen from 5 s to 41 s (lightning flashes only), then the loading screen. The reporter's picture |
| before-watch | 40.7 s | |
| after-skip | 4.6 s | the loading screen 1 s after the last skip; the remaining taps skip the Ruined Village opening; control with the HUD 10.3 s after the Intro loaded (`autostart: player under control`) |
| after-watch | 40.7 s | the watched Intro is unchanged: the scene's message and the Timer arrive together |

No `[crash]` or `missing-target` in any run. After the skip Rynn's ponytail is normal in Ruined Village (the Arokh
detach is 2 s before the end and runs with the skip).

## Open

* The intro movie path (a player who rendered `ootf_intro.mkv`) already fired the exit on a skip; unchanged.
* A Start press after the last scene opens the pause menu, which also pauses the Timer: in the old packs a player who
  kept pressing Start waited even longer. With the fix there is no time left to wait.
