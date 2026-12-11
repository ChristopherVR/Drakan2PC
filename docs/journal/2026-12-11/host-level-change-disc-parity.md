# Host level changes on PAL and USA

Both Windows play builds used the same host exit request to travel from Surdana to the City of the Damned,
back to Surdana, and then to the Inquisitor's Lair. Each logged three native exit arrivals in order and exited
through the input script. The return from the City used the engine's existing Surdana save state.

The disc profiles resolve the native transition, lookup and respawn routines and the pending exit globals.
The rider and dragon respawn call returns, rider input call return, and saved control-word stack offsets
matched in the two executables. Both Windows builds used the Ravenshold New Game test setup and fired its
Northern Tundra exit while mounted. Each arrived in Northern Tundra, ran the rider respawn with Arokh
following, returned control to Arokh, and exited through the script.

Both builds also triggered the Andrellian Isles exit to Crystal Mine while mounted. Control passed to Rynn
in both builds, but the carried rider first stayed in the saddle pose and could not move. The forced dismount
now clears the native scripted motion and parent attachment flags, rejoins the player update list, and runs
the native dismount completion routine. On replay, Rynn walked about 4,900 game units on PAL and 6,800 on
USA in the mine. Both runs exited normally. The Order of the Flame checkpoint repair still needs paired checks.
