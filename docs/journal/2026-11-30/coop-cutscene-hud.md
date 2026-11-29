# Co-op HUD during cutscenes

The HUD used the match phase as its signal to draw. A co-op session can already be in Playing while either client
is looking at a movie, an in-engine scene, or a loading screen. With two connected players, the host showed the
guest's name and health over the live Order of the Flame intro and the scripted Ruined Village opening.

The HUD now uses the local player's current input and camera state. It also recognises the dedicated Order of the
Flame intro across its individual scenes and while the optional rendered movie covers it. The same check keeps
co-op results from taking input during a scene. An open chat line closes and releases its input when the HUD hides.

The test runs are under `build/harness/coop-hud-cutscene-base`, `coop-hud-cutscene-fixed` and
`coop-hud-cutscene-movie`, with separate memory cards for the two clients. The screenshots use the deployed PAL
game and the installed Order of the Flame pack. Both clients kept the party panel out of the live intro and Ruined
Village opening and got it back after skipping to gameplay. A second run held the scoreboard on and checked the
pre-rendered intro. The Ruined Village dialogue subtitles remained visible during the scene.
