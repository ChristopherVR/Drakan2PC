# PAL and USA platform verification

WSL, Android Debug Bridge, and the pinned Android WebGPU download became available after the initial platform checks.
The Windows runtime suite passed all 189 runnable tests, with six fixture-dependent skips. The Python suite ran
681 tests with seven skips after removing a conflicting inherited Git configuration from the test process.

## Linux play folders and AppImage

The Linux builders produced separate PAL and USA native play folders from the verified ISOs. The USA AppImage
started from an isolated XDG data directory, reached the title, and exited through the input recipe. It refused
the PAL ISO before executing guest code.

The USA Linux save replay found a timing problem that applies to both profiles. A native Surdana restore succeeded
after the quickload timeout had already expired. A separate quicksave attempt used only two guest input samples
in that time. Quick operations now measure stalled input samples as well as elapsed time and allow native
serialization and loading to finish. In the follow-up replay, the USA title quickload completed after more than
20 seconds and reported the restored save. The game reached Surdana and exited through the recipe.

## Browser build and storage

A private USA browser build loaded its own boot executable and rendered the title through WebGPU. Enter started
New Game and the runtime played the intro at 29.970 FPS. The public browser build gate remains in place while
the gameplay and save/reload checks continue. The browser persistence tests verify that USA uses its own
IndexedDB mount and that PAL still reads its existing save and settings paths.

## Android package and touch input

The USA ARM64 package compiled, was signed locally, and used the `org.drakanpc.game.usa` application ID. The
PAL manifest retains `org.drakanpc.game`. The USA APK installed on the local Android 35 emulator and loaded the
USA title with touch prompts. Tapping New Game loaded the intro level. The emulator's SwiftShader Vulkan device
was then lost during a presentation call. This run verified touch menu input and the level-load entry. Gameplay
and touch movement remain open.
