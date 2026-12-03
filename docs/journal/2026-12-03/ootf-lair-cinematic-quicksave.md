# Succubus Lair cinematics from the 17:15 quicksave

The Order of the Flame Slot 33 quicksave (`C5D4B6FC09F0`) puts Rynn on the lower route at approximately `(106605, 216486, 161149)`. Both first-bridge harpies are dead and their counter (3197) has reached zero. The active harpy near Rynn is a separate enemy. The Succubus Mirror is already in inventory, and the Mirror counter (3203) has also reached zero.

## Post-Mirror scene 8.0b

Collecting the Mirror arms detector 3214. Rynn has to reach the upper walkway at `(103424, 223024, 173056)` to start the scene. On an unmodified copy of Slot 33, placing her on the walkway at `(103424, 222498, 173056)` started scene 8.0b. It played through, returned control, and revealed the Throne Room objective. This replay used the installed PAL executable and pack `493b53de681b8791`, a copied card, invulnerability, and debug placement to reach the walkway. The route up from the saved position was not walked. The scene and post-scene screenshots and Stomp trace are in `build/harness/ootf-lair-cinematic-mirror-return-1715`.

## Earlier bridge scene 8.0a

The original bridge harpies both send their death messages to counter 3197. At zero it starts timer 3196, which arms detector 3201 after 3.2 seconds. The upper bridge detector links to Stomp Player 3198, whose sequence list contains 8.0a. The scene reveals the Magic Mirror objective.

The timer had expired in Slot 33. On replay, placing Rynn inside detector 3201 changed its occupancy bit, but the linked player stayed idle. Walking back across the detector and placing Rynn at two points on the far half also failed to start the scene. Removing the restored spiral-puzzle animation, clearing the detector's message string, and changing the player's sequence order were tested in separate copies. Each reproduced the failure. The spiral-puzzle animation also ran alongside 8.0b on the untouched copy. The reason 3201 did not dispatch 8.0a remains unconfirmed. The replay folders share the `ootf-lair-cinematic-` prefix under `build/harness`.

The original quicksave retained its SHA-256 hash throughout the review.
