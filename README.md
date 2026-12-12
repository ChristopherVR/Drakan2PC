<h1 align="center">
  <a href="https://chrisvjrooyen.github.io/Drakan2PC/">
    <img src="docs/site/readme.svg" width="100%" alt="Drakan2PC — Drakan: The Ancients’ Gates">
  </a>
</h1>

<p align="center">
  <strong>Drakan2PC</strong> recompiles <em>Drakan: The Ancients’ Gates</em> from your own PlayStation 2 disc.<br>
  Play on Windows, Linux, Android or in a desktop browser.
</p>

<p align="center">
  <a href="https://chrisvjrooyen.github.io/Drakan2PC/get-started.html"><strong>Installation walkthrough</strong></a> &nbsp;·&nbsp;
  <a href="https://github.com/chrisvjrooyen/Drakan2PC/releases/latest">Latest release</a> &nbsp;·&nbsp;
  <a href="https://chrisvjrooyen.github.io/Drakan2PC/#features">Compare graphics</a> &nbsp;·&nbsp;
  <a href="https://chrisvjrooyen.github.io/Drakan2PC/browser.html">Browser player</a>
</p>

## Get started

Make a plain `.iso` from your **PAL (SCES-500.06)** or [**USA (SCUS-971.28, English only)**](docs/guides/install.md#usa-disc-support)
disc. Allow **one to two hours** for the first build. Keep the ISO in place because the game reads it while you play.

Download the [Windows installer][setup] (`DrakanPC-Setup.exe`) or [builder ZIP][builder] (`DrakanPC-Builder.zip`).
If you use the ZIP, extract it and open a terminal in the folder containing `scripts`.

| Platform | First step |
| --- | --- |
| [Windows](docs/guides/install.md) | Run [Setup][setup], choose your ISO and leave **Build the game now** selected. |
| [Linux](docs/guides/linux.md) | On Ubuntu or Debian, run `bash scripts/buildtool/Build-Drakan.sh` from the extracted [builder][builder]. |
| [Android](docs/guides/android.md) | For ARM64, select **Also build a private Android APK** in [Setup][setup]. For x86-64, use the [builder ZIP][builder]. |
| [Browser](docs/guides/browser.md) | Select **Browser version** in [Setup][setup] with WSL, or use `--web` on Linux. Open your build and ISO in the [browser player][player]. |

The downloads contain the tools to build the game locally. Keep your built games and APKs private.

[Windows requirements](docs/guides/install.md#before-you-start) ·
[Troubleshoot a build](docs/guides/troubleshooting.md) ·
[Back up or convert saves](docs/guides/saves.md)

[setup]: https://github.com/chrisvjrooyen/Drakan2PC/releases/latest/download/DrakanPC-Setup.exe
[builder]: https://github.com/chrisvjrooyen/Drakan2PC/releases/latest/download/DrakanPC-Builder.zip
[player]: https://chrisvjrooyen.github.io/Drakan2PC/browser.html

## Explore

<p align="center">
  <a href="docs/guides/linux.md"><img src="https://github.com/chrisvjrooyen/Drakan2PC/releases/download/site-media-20261028/linux-gameplay.jpg" width="42%" alt="Rynn in Surdana in the native Linux player"></a>
  <a href="https://chrisvjrooyen.github.io/Drakan2PC/#ui-title"><img src="https://github.com/chrisvjrooyen/Drakan2PC/releases/download/site-media-20261028/modern-inventory.jpg" width="56%" alt="The mouse-driven inventory in the Windows player"></a>
  <br>
  <sub>Surdana on Linux &nbsp;◆&nbsp; The new inventory on Windows</sub>
</p>

### Play your way

- **Graphics.** Keep the original 30 FPS, switch to 60 or uncap the frame rate.
  [Compare the PC enhancements](https://chrisvjrooyen.github.io/Drakan2PC/guides/enhancements.html)
  and [build HD textures and movies](docs/guides/extras.md) from your disc.
- **Controls.** Use mouse look and WASD, remap keys or connect a controller.
  The [controls guide](docs/guides/controls.md) covers movement on foot and flight with Arokh.
- **Co-op and arenas.** [Play the campaign together or host a match](docs/guides/multiplayer.md)
  on a trusted LAN or private VPN. Everyone needs the same release and disc region.

Press **F1** to open [PC settings](docs/guides/settings.md). Available options [vary by platform](docs/reference/portability.md).

### Build a campaign

Use the [level editor](docs/guides/editor.md) to place creatures, write dialogue and connect levels.
Follow the [editor task guides](https://chrisvjrooyen.github.io/Drakan2PC/guides/editor-tasks.html)
to build a puzzle or an arena, then [share your mod pack](docs/guides/mods.md).
The [Save Game Editor](docs/guides/save-editor.md) can change items, skills and quest progress in a local save.

### Work on Drakan2PC

[Build from source](BUILDING.md) · [Developer documentation](docs/README.md) ·
[Report an issue](https://github.com/chrisvjrooyen/Drakan2PC/issues/new/choose)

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
