# Air Current markers in Alwarren

The 13:51 Order of the Flame quicksave in Slot 33 showed a red **Trigger** graphic above the passage toward the Bell Hammer room. Three Air Current volumes above the room had their marker visibility bit set. The active `BarrierTop` force field was visible through the graphic.

The retail Air Currents that use this marker model keep the visibility bit clear. Clearing the flag in the converted level alone left the graphic on screen because the quicksave restored the old flag. The runtime now clears bit 0 at handle offset `+0x04` on live Air Current actors (`0x1006f`) after an Order of the Flame level loads or a save restores. The current's activation state, speed, and volume stay intact.

The copied quicksave reproduced the graphic on the original executable. In the rebuilt game, the same save showed the blue force field without the red graphic. RAM captures matched the force field's active state before and after the change. F5 wrote a new quicksave, and a later F8 load kept the markers hidden. A fresh Alwarren load also left bit 0 clear on all 32 Air Current actors. The installed game passed the same quickload check, and the original save kept its SHA-256 hash.
