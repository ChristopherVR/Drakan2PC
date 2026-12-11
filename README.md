# Drakan2PC

Play **Drakan: The Ancients’ Gates** on Windows, Linux, Android or in a desktop browser.
The builder recompiles the game locally from your own plain ISO. Use PAL (SCES-500.06)
or [USA (SCUS-971.28, English only)](docs/guides/install.md#usa-disc-support).

**[Step-by-step installation](https://chrisvjrooyen.github.io/Drakan2PC/get-started.html)** ·
[Latest release](https://github.com/chrisvjrooyen/Drakan2PC/releases/latest) ·
[Controls](docs/guides/controls.md) · [Troubleshooting](docs/guides/troubleshooting.md)

![Surdana in the Linux player](https://github.com/chrisvjrooyen/Drakan2PC/releases/download/site-media-20261028/linux-gameplay.jpg)

## Get started

Download the named file under **Assets** in the latest release. For the ZIP, extract it and open
a terminal in the folder containing `scripts`. Allow one to two hours for the first build.

| Platform | Download | First step |
| --- | --- | --- |
| [Windows](docs/guides/install.md) | DrakanPC-Setup.exe | Run Setup, pick your ISO and leave **Build the game now** selected. |
| [Linux](docs/guides/linux.md) | DrakanPC-Builder.zip | Run `bash scripts/buildtool/Build-Drakan.sh` on Ubuntu or Debian. |
| [Android](docs/guides/android.md) | DrakanPC-Setup.exe or DrakanPC-Builder.zip | Tick **Also build a private Android APK** for ARM64. Use the ZIP for x86-64. |
| [Browser](docs/guides/browser.md) | DrakanPC-Setup.exe or DrakanPC-Builder.zip | Select **Browser version** on Windows with WSL, or use the Linux builder with `--web`. |

Keep your ISO in place for play. Keep built games and APKs private.

## Explore

- [PC enhancements and screenshots](https://chrisvjrooyen.github.io/Drakan2PC/guides/enhancements.html) · [Settings](docs/guides/settings.md) · [HD textures and movies](docs/guides/extras.md)
- [Multiplayer and co-op](docs/guides/multiplayer.md) · [Save conversion](docs/guides/saves.md) · [Mod packs](docs/guides/mods.md) · [Editor](docs/guides/editor.md)
- [Build from source](BUILDING.md) · [Developer documentation](docs/README.md) · [Report an issue](https://github.com/chrisvjrooyen/Drakan2PC/issues/new/choose)

## Licenses

The project is licensed under the [GNU General Public License v3.0](LICENSE). Third-party components keep their own
licences; see [LICENSES.md](LICENSES.md) and [THIRD_PARTY.md](THIRD_PARTY.md).

## Legal notice

Drakan2PC is an unofficial fan project. It is not affiliated with, endorsed by or sponsored by Surreal Software,
Sony Interactive Entertainment, Warner Bros. Games or any other holder of rights in *Drakan: The Ancients' Gates*.

- **Bring your own game.** Source and installer packages contain no disc images, game executables,
  translated game code or playable game data. The game is built locally from a disc image you make from a disc you own.
  Documentation links to separately hosted screenshots and short demonstration clips; these are not game packs.
- **Use your own disc.** Do not download disc images you do not own, and do not share disc images, built games or
  files generated from your disc. This project does not support piracy.
- **Trademarks.** Drakan is a trademark of its respective owner. PlayStation and PS2 are trademarks of Sony
  Interactive Entertainment Inc. NVIDIA, RTX and DLSS are trademarks of NVIDIA Corporation. All other trademarks
  belong to their owners and are used only to identify the products they refer to.
- **No warranty.** The software is provided as is, without warranty of any kind, as set out in the GPL.
- **Rights holders** with concerns about this project can open an issue on this repository to contact the maintainer.
