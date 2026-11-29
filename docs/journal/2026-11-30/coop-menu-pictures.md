# Campaign pictures in multiplayer menus

The Host, Join and Lobby cards look up a co-op level by its engine name. The build used to supply pictures under
arena names such as `Surdana Meadow`. The co-op card looked for `Level 1A - Surdana` and drew an overhead sketch
even though the arena's picture was installed.

The Windows PAL build now asks the existing picture generator to capture campaign levels under their own names.
It uses the native start camera and private memory cards. The capture must match the level active at the screenshot,
and the same crop removes the native HUD while leaving out the opening objective notices on playable maps. The
generator reads campaign levels from enabled packs and keeps arena captures on their authored cameras.

An installed level with no usable screenshot still has a sketch. The direct start check on this PAL disc rejected
`Level 6 - Transition to Desert`, so the build skips that entry. Explicit capture requests still report a failure
if a requested level cannot be captured. Generated images stay in the local play folder.

Two game instances from the deployed play folder ran the normal LAN menus with no preview-directory override.
Switching from Surdana to Kragmor changed the Host picture from Rynn on foot to Arokh in flight. The guest saw the
Surdana picture on the Join Game card and again in the lobby with both players listed. Screenshots are under
`build/harness/campaign-preview-menu`. The converted intro and book scenes also produced valid stills in the
capture probe. Grimstone Mines keeps its low lighting, and Succubus Lair and Volcanic use camera placements beyond
obstructed arrivals. The Order of the Flame intro captures the live owl scene after the opening logos.
