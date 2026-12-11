Drakan: The Ancients' Gates source and builders for Windows, Linux and Android (preview).


**You need your own PAL (SCES-500.06) or USA (SCUS-971.28) disc image.** The download contains source code, build scripts
and build tools only: run `DrakanPC-Setup.exe`, pick your `.iso`, and the game is built on your PC (one to two hours
the first time). No game files are included or downloaded.

**PAL is recommended. USA is experimental.** The USA game is English-only, uses separate saves and lacks foliage
wind. Use PAL for Order of the Flame. Missing magic crystal effects and encounter logic can block USA progress.
A complete USA playthrough remains unverified.

- `DrakanPC-Setup.exe`: guided installer (bundles PowerShell, Python and the prebuilt recompiler).
- `DrakanPC-Builder.zip`: the same builder as a zip, for people who already have PowerShell 7, Python 3.11+ and Node.js 22.18+ (no Git needed). It asks where the game goes on its first run.
- On Linux, extract `DrakanPC-Builder.zip` and run `bash scripts/buildtool/Build-Drakan.sh "/path/to/Drakan.iso"` from the extracted folder. Add `--appimage` to build a private x86-64 AppImage.
- **Android preview.** You may encounter issues while playing. On Windows, select **Also build a private Android APK** in the setup wizard. It downloads missing JDK and Android SDK tools on first use and prompts you to review the Android SDK licenses. It builds Windows first and writes the APK to `build/game-android` for PAL or `build/game-android-usa` for USA. The APK contains your own ISO. Keep it private. The guide also covers the CLI on Windows and Linux. Install it on an ARM64 device with
  Android 8 or later and a Vulkan GPU. Open **Drakan PC (Preview)** to start the game with touch controls or a controller.
  [Android build guide](https://christophervr.github.io/Drakan2PC/guides/android.html)
- `DrakanEditor-Setup.exe` / `DrakanEditor-Portable.zip`: the level and mod editor. `DrakanSaveEditor-Setup.exe` /
  `DrakanSaveEditor-Portable.zip`: the save editor. They read your own disc image and saves; no game data is included.
- Browser version. Choose a PAL or USA ISO and enable the browser build in the installer (needs WSL with Ubuntu).
  Play with `Play-Browser.cmd` or on the [browser player page](https://christophervr.github.io/Drakan2PC/).

**Antivirus warnings.** Windows Defender checks the downloads before publishing. The VirusTotal section below
reports the results from other engines, including any detections. A matching SHA-256 confirms that your copy matches
the release; it does not prove the file is safe. Compare `Get-FileHash .\DrakanPC-Builder.zip` with `SHA256SUMS.txt`,
or use `EDITOR-SHA256SUMS.txt` for the editor downloads. If your scanner blocks a file, do not bypass the warning.
[Open an issue](https://github.com/chrisvjrooyen/Drakan2PC/issues) with the exact filename, checksum and detection name
so the maintainers can investigate.

See the [README](https://github.com/ChristopherVR/Drakan2PC#readme) for requirements, controls and the legal notice.
