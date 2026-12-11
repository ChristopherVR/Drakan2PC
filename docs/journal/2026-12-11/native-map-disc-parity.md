# Native Map mouse input on PAL and USA

Each Windows build loaded its own Surdana quicksave and opened the original inventory's Map tab through native
page navigation. Both captured the Palace marker from the game's image draw. The same pointer replay clicked
the marker and right-clicked the Map. Both returned to gameplay, captured a final screenshot, and exited through
the script.

The disc profile supplies the native Map draw entries, marker-image and primitive call returns, marker state
query, and map table address. The input test covers selecting a different native record through the relocated
table when the other inventory mouse controls are off. The Modern full-screen map still needs its own paired
verification.
