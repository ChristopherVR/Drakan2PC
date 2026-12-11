# Numbered quick slots on PAL and USA

Both Windows builds loaded a native Surdana save, assigned the dagger to the first quick slot, and used it
with the `1` key. The native quick list contained cell zero and both memory snapshots showed the dagger
switch from unequipped to equipped. A second press reported that the same cell was already equipped.
Both runs exited through the script.

The slot list and inventory controller layout matched. The regional profile supplies the player context,
scripted-input word, summon state, movement flags, and the native selector and tap hook addresses. The
input tests exercise a relocated player pointer and the regional refusal conditions. The USA Android
runtime linked with the portable input changes. Portable hotkeys and the Windows controller hold
gesture still need paired live checks.
