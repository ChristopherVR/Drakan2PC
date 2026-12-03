# OotF Bell Hammer inventory removal

The Islands bell detector (6167) checked for the Bell Hammer of Alwarren and fired once, but left the item in Rynn's inventory. The converter now enables the native Trigger Detector field `Remove Item If Triggered?`. The original lock links still start the bell scene and open the route to Rift Crystal.

In a private replay of the installed baseline, inventory snapshots showed the hammer after pickup, after ringing, and on arrival in Rift Crystal. With the new detector, the hammer and its inventory cells cleared when the bell rang. Rynn entered Rift Crystal on foot with the hammer absent. The comparison runs and their inventory dumps are under `build/bell-hammer/`.

The local install updates only the Islands level. The converter kept save build `493b53de681b8791` and save revision `10`. An Islands quicksave made with the baseline and the hammer still in inventory restored under the installed fix and consumed the hammer at the bell.

## Save upgrade

The PAL save loader repairs compatible OotF saves from Rift Crystal onward and daytime Islands saves whose object
table marks detector 6167 removed. The repair matches the Resources Bell Hammer class and its carried slot. It clears
the handle and its continuation cells in Rynn's raw inventory, then removes the matching slot from her carried-item
stream. Saved actor slots keep their indices, and the existing save guard backs up the original before loading the
repair.

The player's Islands Night quicksave in slot 33 was backed up and repaired directly. Every save record other than
Rynn's inventory-bearing record retained its original bytes. A private copy loaded, saved and reloaded with the
remaining ten items and no world pickup for the spent hammer. The replay logs are under `build/bell-hammer/`.
