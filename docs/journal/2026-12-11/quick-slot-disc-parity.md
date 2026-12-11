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
Both builds reported the native confirmation and exited cleanly.

A separate Windows check sent A through the operating system's XInput interface with a temporary virtual
Xbox 360 controller. With script input and automatic menu taps disabled, both builds started New Game and
loaded Surdana on empty, separate cards. Both exited with code 0. This covers host polling and title input.

The browser and Android players now run the same held-button gesture, right-stick stepper and native pad
override as the desktop player. Both browser builds loaded the two-item Surdana fixture through their own
save directories, stepped from the dagger to the bow through the standard browser gamepad mapping and
put away the bow when R1 was released. Both reported the native slot 2 confirmation.

On Android 35, a temporary Xbox-layout controller registered through Android's input stack opened the
same bar on both builds. USA selected and put away the bow. PAL selected and equipped the bow from the
dagger, then cycled back to the dagger. PAL loaded the fixture after enabling the existing character-motion
pack recorded with the save. The test used Android's [uinput tool](https://android.googlesource.com/platform/frameworks/base/+/android-15.0.0_r5/cmds/uinput/README.md).

Both fresh native Linux builds selected the second slot and put away the bow. Pressing `2` then equipped it
again. Both logged the native confirmations and exited through the script. The rebuilt USA AppImage also
passed the controller replay. The initial USA replay had used an older native play folder. Browser and
Android numbered shortcuts and physical controller hardware still need paired checks.
