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
serialization and loading to finish. In the follow-up replay, the USA title quickload completed after more than
20 seconds and reported the restored save. The game reached Surdana and exited through the recipe.

## Browser build and storage

A private USA browser build loaded its own boot executable, played the intro at 29.970 FPS, and reached Surdana
through WebGPU. PAL played its intro at 25 FPS and also reached Surdana. The browser stored the PAL Surdana
quicksave in the existing IndexedDB card. The USA build opened its own IndexedDB store for options and
cards. A later USA replay left gameplay after a native indirect guest call resolved to zero. The public browser
builder still requires PAL while the gameplay fault and the paired save and reload checks remain open.

## Android package and touch input

The USA ARM64 package compiled, was signed locally, and used the `org.drakanpc.game.usa` application ID. The
PAL manifest retains `org.drakanpc.game`. The USA APK installed on the local Android 35 emulator and loaded the
USA title with touch prompts. Tapping New Game loaded the intro level. The emulator's SwiftShader Vulkan device
was then lost during a presentation call. With the host GPU enabled, the USA build reached Surdana, opened and
closed the pause menu by touch, and moved Rynn with the on-screen stick.
