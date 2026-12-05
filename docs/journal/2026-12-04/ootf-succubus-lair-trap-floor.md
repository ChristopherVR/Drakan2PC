# Succubus Lair trap floor

Slot 33 (`8252AD023681`) loaded inside the Wartok trap with the entrance spikes extended and the Wartok dead. The original escape route is through the floor at the back of the room. A detector below that floor retracts the spikes in the lower passage. [PC walkthrough](https://cdn.nivoli.com/the-spoiler/ACTION/Surreal/drakan.1.html)

Floor A through H (objects 2646–2653) carry a zero-health override in the PC level. The PAL Ground Object damage handler ignores hits at zero health, so the converted boards stayed in the registry after melee contact. A separate unpatched run broke enough of the 100-health inner floor pieces to drop into the tunnel while all eight outer pieces stayed intact. The converter now gives the eight outer pieces one hit point. Their original fall behavior and the lower gate's detector still run in the engine.

On a private copy of Slot 33, the patched pack loaded through F8. Rynn crouched and struck the floor using the equipped weapon, dropped roughly 3,700 units, and walked through the lower spike gate to (191475, 216510, 169915). Damage stayed enabled throughout the replay. The source fix produced the same level bytes as the tested archive, and the installer replaced only the Order of the Flame pack. The installed archive matches the tested archive, and the original quicksave retains its starting SHA-256 hash.

The formats package passed type checking and all 886 tests. Runs and captures are in `build/harness/live-drive/succubus-wartok-angles-stock` and `build/harness/live-drive/succubus-wartok-escape-copy`.
