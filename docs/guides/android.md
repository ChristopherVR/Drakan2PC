# Build the Android preview

Build a private ARM64 APK on an x86-64 Windows or Linux PC from your own PAL SCES-500.06 ISO. You need an ARM64 phone or tablet with Android 8 or later, OpenGL ES, and a game controller. The preview uses software rendering and skips the startup movies. Gameplay and saves have been tested in an Android 15 emulator.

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

Copy the same ISO to the Android device. Open **Drakan PC**, choose the ISO and let the app import it. Allow space for the imported copy. Connect a controller and choose **Play Drakan**. The app keeps the imported ISO and memory cards in its own storage.
