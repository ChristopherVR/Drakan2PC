# Build the Android preview

The release builder ZIP can cross-compile an ARM64 APK on an x86-64 Windows or Linux PC. You need your own PAL SCES-500.06 ISO, an ARM64 phone or tablet with Android 8 or later, OpenGL ES, and a game controller. This preview uses the software GS and Android audio output. The startup movies are skipped.

Install PowerShell 7, Python 3.11 or newer, and JDK 17 or newer on the build PC. Set `JAVA_HOME` to the JDK and `ANDROID_HOME` to the Android SDK. Install these SDK packages with Android Studio or `sdkmanager`.

```text
platforms;android-35
build-tools;35.0.0
cmake;3.22.1
ndk;28.2.13676358
platform-tools
```

From the extracted builder ZIP or source checkout, run the canonical builder with the path to your PAL ISO.

```sh
pwsh -File scripts/buildtool/Build-LocalGame.ps1 -IsoPath "/path/to/Drakan.iso" -TargetPlatform android -WorkDir build/final-game -Jobs 4
adb install -r build/final-game/DrakanPC-arm64.apk
```

Add `-Incremental` when reusing the work directory. Keep its `android-local.keystore` so updates install over your existing app and saves. The APK contains locally compiled game code and should stay private.

Copy the same ISO to the Android device. Open **Drakan PC**, choose the ISO and let the app import it. Allow space for the imported copy. Connect a controller and choose **Play Drakan**. The app keeps the imported ISO and memory cards in its own storage.
