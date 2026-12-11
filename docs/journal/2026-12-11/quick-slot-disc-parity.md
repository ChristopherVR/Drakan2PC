# Numbered quick slots on PAL and USA

Both Windows builds loaded a native Surdana save, assigned the dagger to the first quick slot, and used it
with the `1` key. The native quick list contained cell zero and both memory snapshots showed the dagger
switch from unequipped to equipped. A second press reported that the same cell was already equipped.
Both runs exited through the script.

The slot list and inventory controller layout matched. The regional profile supplies the player context,
scripted-input word, summon state, movement flags, and the native selector and tap hook addresses. The
input tests exercise a relocated player pointer and the regional refusal conditions. The USA Android
runtime linked with the portable input changes.

The Windows input harness later marked the Dagger and Short Wood Bow on separate PAL and USA cards.
Holding R1 opened the two-item bar at index 0. Moving the right stick moved the selection to index 1
while the bow remained equipped. Releasing R1 used that selection to put away the bow and closed the bar.
Both builds reported the native confirmation and exited cleanly. The replay uses the scripted pad,
so physical controllers and portable hotkeys remain open.

A separate Windows check sent A through the operating system's XInput interface with a temporary virtual
Xbox 360 controller. With script input and automatic menu taps disabled, both builds started New Game and
loaded Surdana on empty, separate cards. Both exited with code 0. This covers host polling and title input.
