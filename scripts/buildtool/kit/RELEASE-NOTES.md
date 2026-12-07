Drakan: The Ancients' Gates source and builders for Windows, Linux and Android (preview).


**You need your own disc image of the PAL release (SCES-500.06).** The download contains source code, build scripts
and build tools only: run `DrakanPC-Setup.exe`, pick your `.iso`, and the game is built on your PC (one to two hours
the first time). No game files are included or downloaded.

- `DrakanPC-Setup.exe`: guided installer (bundles PowerShell, Python and the prebuilt recompiler).
- `DrakanPC-Builder.zip`: the same builder as a zip, for people who already have PowerShell 7, Python 3.11+ and Node.js 22.18+ (no Git needed). It asks where the game goes on its first run.
- On Linux, extract `DrakanPC-Builder.zip` and run `bash scripts/buildtool/Build-Drakan.sh "/path/to/Drakan.iso"` from the extracted folder. Add `--appimage` to build a private x86-64 AppImage.
- **Android preview.** You may encounter issues while playing. Extract `DrakanPC-Builder.zip` on an x86-64 Windows or Linux PC. Set up the Android SDK, then run
  `pwsh -File scripts/buildtool/Build-LocalGame.ps1 -IsoPath "/path/to/Drakan.iso" -TargetPlatform android -WorkDir build/final-game`.
  This creates a private `build/final-game/DrakanPC-arm64.apk` with your PAL ISO bundled inside. Install it on an ARM64 device with
  Android 8 or later and a Vulkan GPU. Open **Drakan PC (Preview)** to start the game with touch controls or a controller.
  [Android build guide](https://christophervr.github.io/Drakan2PC/guides/android.html)
- `DrakanEditor-Setup.exe` / `DrakanEditor-Portable.zip`: the level and mod editor. `DrakanSaveEditor-Setup.exe` /
  `DrakanSaveEditor-Portable.zip`: the save editor. They read your own disc image and saves; no game data is included.
- Browser version: tick it in the installer (needs WSL with Ubuntu), then play it with `Play-Browser.cmd` or on the
  [browser player page](https://christophervr.github.io/Drakan2PC/).

**Antivirus warnings.** Antivirus engines can flag new files, including unsigned packages and build scripts, as a
generic trojan. Windows Defender scans every file before it is published, and the VirusTotal section below links the full
multi-engine report of each file. To check your copy, compare `Get-FileHash .\DrakanPC-Builder.zip` with
`SHA256SUMS.txt`. If your scanner still blocks a file whose checksum matches, report it to that vendor as a false
positive and [open an issue](https://github.com/ChristopherVR/Drakan2PC/issues) with the detection name.

See the [README](https://github.com/ChristopherVR/Drakan2PC#readme) for requirements, controls and the legal notice.
