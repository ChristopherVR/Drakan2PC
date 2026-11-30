# Mounted return to Alwarren freezes Arokh

Copies of Order of the Flame slots 1 and 3 loaded into Alwarren with a working pause menu. The native game received
forward and backward commands and set the inventory request bit, but Arokh stayed at the same coordinates and the
inventory never opened. The copied Islands save responded to the same controls.

The Islands crossing restored an earlier Alwarren visit from the slot's `.rlt`. Its destination exit at
`(221184, 57763, 385024)` retained 16 links to Arokh. After respawning the mounted pair, the transition at `0x362d38`
broadcast Off (`0x1002`) from that exit. Arokh's `0x27d0e0` handler removed him from both update lists and set his Off
flag before the engine wrote the `.rsg`. A crossing with a fresh destination had no links on the matching exit and
saved Arokh with both list flags set.

The runtime ignores the arrival marker's Off message for the controlled Arokh during that mounted handoff. After
loading an affected checkpoint outside a sequence, it sends the native On message once to restore Arokh's update
lists. Both changes apply to Order of the Flame. No pack conversion or save format change is required.

The rebuilt game reopened inventory and moved Arokh after loading a copy of the affected slot. A replay used a
test placement to reach the Islands exit and took the native save-and-crossing path. Arokh joined both update lists
in Alwarren, moved, and opened inventory. The new checkpoint carried both update flags and reloaded with movement
and inventory working without the recovery path. The runs and RAM samples are under `build/alwarren-slot1/`.
