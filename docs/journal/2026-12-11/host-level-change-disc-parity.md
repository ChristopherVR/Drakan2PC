# Host level changes on PAL and USA

Both Windows play builds used the same host exit request to travel from Surdana to the City of the Damned,
back to Surdana, and then to the Inquisitor's Lair. Each logged three native exit arrivals in order and exited
through the input script. The return from the City used the engine's existing Surdana save state.

The disc profiles resolve the native transition, lookup and respawn routines and the pending exit globals.
The rider and dragon respawn call returns, rider input call return, and saved control-word stack offsets
matched in the two executables. Both Windows builds used the Ravenshold New Game test setup and fired its
Northern Tundra exit while mounted. Each arrived in Northern Tundra, ran the rider respawn with Arokh
following, returned control to Arokh, and exited through the script.

An arrival in a level without a dragon and the Order of the Flame checkpoint repair still need paired checks.
