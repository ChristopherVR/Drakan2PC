# PAL and USA platform verification

WSL, Android Debug Bridge, and the pinned Android WebGPU download became available after the initial platform checks.
The Windows runtime suite passed all 189 runnable tests, with six fixture-dependent skips. The Python suite ran
681 tests with seven skips after removing a conflicting inherited Git configuration from the test process.

## Linux play folders and AppImage

The Linux builders produced separate PAL and USA native play folders from the verified ISOs. Each AppImage
started from an isolated XDG data directory, reached the title, and exited through the input recipe. Each refused
the opposite disc before executing guest code.

The USA Linux save replay found a timing problem that applies to both profiles. A native Surdana restore succeeded
after the quickload timeout had already expired. A separate quicksave attempt used only two guest input samples
in that time. Quick operations now measure stalled input samples as well as elapsed time and allow native
serialization and loading to finish. Opening the slot screen refreshes the scanning deadline, and a successful
native restore completes the quickload even while the loading screen is visible.

The paired native Linux runs (`pal-linux-slot-screen-progress` and `usa-linux-slot-screen-progress`) restored each
disc's isolated Surdana quicksave from the title, replaced it in gameplay, and loaded the new save. The lifecycle
reported successful native writes and two successful restores on both discs under their own card prefixes. Both
runs captured the restored world and exited cleanly through the recipe.

The `pal-linux-custom-walk` and `usa-linux-custom-walk` replays loaded the same Surdana landing from each disc's
card, held a custom `H = LSTICK_UP` binding for 46 input samples, and moved Rynn away from the landing by about
3,900 game units horizontally. Both runs captured the destination and exited cleanly. Linux controller and
combat workflows still need paired checks.

## Browser build and storage

The USA browser build loaded its own boot executable, played the intro at 29.970 FPS, and reached playable
Surdana through WebGPU. PAL played its intro at 25 FPS and reached the same scene. Each build wrote Slot 33
with F5, then restored it from the title with F8 after a page reload. The two records and settings coexisted on
the same loopback origin in `/persist` for PAL and `/persist-usa` for USA, with the correct disc save prefixes.
Each title only listed its own save. Both discs can now use the standard browser builders. A native indirect guest
call resolved to zero in an earlier USA replay. It did not recur in the paired save and reload runs.

Each browser build also refused the other disc in a separate loopback session before displaying its title.

Rebuilt browser packages from commit `9c149db2` started New Game on both discs and ran in Surdana. In each
fresh browser session, F5 returned from the native save screen to gameplay and F8 restored the quicksave
in the same session. The rebuilt USA session ran for about 16 minutes through the restore. The earlier
null guest call did not recur in this run.

## Android package and touch input

The USA ARM64 package compiled, was signed locally, and used the `org.drakanpc.game.usa` application ID. The
PAL manifest retains `org.drakanpc.game`. The USA APK installed on the local Android 35 emulator and loaded the
USA title with touch prompts. Tapping New Game loaded the intro level. The emulator's SwiftShader Vulkan device
was then lost during a presentation call. With the host GPU enabled, the USA build reached Surdana, opened and
closed the pause menu by touch, and moved Rynn with the on-screen stick.

PAL completed the same Surdana pause, resume, and touch movement on Android 35 with the host GPU. The standard
Windows build entry point produced the USA APK with its own application ID, and both packages installed side by
side on the 16 GB test emulator. The installer uses separate Android work directories and signing keys for the
two discs.

Both apps saved Surdana to the first manual slot through the touch pause menu. Each fresh app process then listed
its own Surdana save under Continue, loaded it, and returned to the playable world with touch controls visible. The
USA title had no saved game after PAL wrote its first slot. The runtime reported separate `mc0` paths for the two
package IDs. Android controller and later gameplay checks remain open.
