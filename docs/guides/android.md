# Build the Android preview

Build a private ARM64 APK on an x86-64 Windows or Linux PC from your own PAL SCES-500.06 ISO. You need an ARM64 phone or tablet with Android 8 or later and a Vulkan GPU. You can play with touch controls or a game controller. The game skips the startup logo and plays the opening movie when you choose **New Game** in The Ancients' Gates.

## Set up the builder

Extract `DrakanPC-Builder.zip` from a release that lists Android support, or use a source checkout.
[GitHub releases](https://github.com/ChristopherVR/Drakan2PC/releases)

Install PowerShell 7, Python 3.11 or newer, and JDK 17 or newer on the build PC. Set `JAVA_HOME` to the JDK and `ANDROID_HOME` to the Android SDK. Install these SDK packages with Android Studio or `sdkmanager`.

```text
platforms;android-35
build-tools;35.0.0
cmake;3.22.1
ndk;28.2.13676358
platform-tools
```

## Build and install the APK

From the extracted builder folder or source checkout, run the build command with the path to your PAL ISO.

```sh
pwsh -File scripts/buildtool/Build-LocalGame.ps1 -IsoPath "/path/to/Drakan.iso" -TargetPlatform android -WorkDir build/final-game -Jobs 4
```

Enable USB debugging on your Android device, connect it to your PC, and install the APK with `adb`.

```sh
adb install -r build/final-game/DrakanPC-arm64.apk
```

Add `-Incremental` when reusing the work directory. Keep its `android-local.keystore` so updates install over your existing app and saves. The APK contains locally compiled game code and should stay private.

Copy the same ISO to the Android device. Open **Drakan PC**, choose the ISO and let the app import it. Allow space for the imported copy. Choose **Play Drakan**. The app keeps the imported ISO and memory cards in its own storage.

## Play with touch

Tap menu entries, inventory tabs, items and map markers directly. Tap an equipment item to use or equip it. In a shop, tap stock to buy it or tap an item in your Equipment tab to sell it, then tap the confirmation choice. Drag controls such as volume sliders and movable inventory items. Use the on-screen **Back** button in the upper right of the original game menus or the Android Back action.

Drag the lower-left control to move and swipe the right side to look or aim. Hold **Crouch** beside the movement
control. Tap **Lock** to acquire or release a target, and **Cycle** to switch to the next available target. The
three round buttons handle attack, jump and interaction on foot, and breath, climb and dive on Arokh. Tap **More**
beside movement for the remaining actions. You can move while holding another control with a second finger.
Touch prompts appear in the menus. Using a game controller hides the on-screen gameplay controls until you touch the screen.

Gameplay uses the phone's landscape aspect by default. The title artwork extends to the edges while keeping its
original proportions in the center. Movies keep their original framing. Change **Aspect ratio** in the display
settings if you prefer a narrower view. Vulkan defaults to PS2 internal resolution and scales the image to the display.

## Include Order of the Flame

Pass `-ModDirectory "/path/to/mods"` when the directory contains your locally converted `ootf-levels.zip`. For example, use `-ModDirectory dist/DrakanPC/mods` if the pack is already installed in your local PC play folder. The private APK installs the pack on the first launch and enables it for new installs. Choose **Drakan: Order of the Flame** on the campaign picker. Keep the APK private and allow space for the installed pack in addition to the APK and ISO.

Keep passing `-ModDirectory` on incremental builds that should include the campaign. The app keeps existing campaign saves and activation settings when you install an update.
