# Install on Linux

Build and play the native Linux version from your own PAL disc image. Use `DrakanPC-Builder.zip` or a Git checkout and run the Linux bootstrap directly in your terminal. The bootstrap uses native Linux tools and requires no Wine. `DrakanPC-Setup.exe` is the Windows installer and invokes the Windows build toolchain.

The Linux builder produces a local x86-64 play folder at `dist/DrakanPC-linux`. The release builder ZIP can also package your local build as an AppImage. The [Android preview](android.md) uses a separate ARM64 build from the same builder kit.

![Rynn in Surdana in the native Linux player](https://github.com/ChristopherVR/Drakan2PC/releases/download/site-media-20261028/linux-gameplay.jpg)

## Before you start

You need your own **PAL SCES-500.06** release as a plain `.iso`. The USA release (SCUS-971.28) is an experimental Windows-only build for now: see [USA disc support](install.md#usa-disc-support-experimental). The Linux builder checks the disc and stops before compiling if it is the USA release.

### Build specs (one time)

| Requirement | What you need |
| --- | --- |
| Architecture | **x86-64 Linux**; this bootstrap does not support ARM |
| Distribution | Ubuntu **22.04 or newer** is the validated environment; automatic dependency installation supports Debian/Ubuntu |
| Memory | 16 GB or more; compiling the generated game code is memory-heavy (use `--jobs 1` with less) |
| CPU | Any x86-64 CPU; more cores build faster. `--jobs` sets how many build jobs run (see below) |
| Disk space | About 10 GB free, plus your ISO |
| Network | Internet access for the source checkout, packages and pinned build tools |
| Permissions | `sudo` access if required system packages are missing |

### Game specs (to play)

| Requirement | What you need |
| --- | --- |
| Desktop | A graphical desktop (X11, or Wayland with XWayland) with audio |
| Graphics | A GPU with **Vulkan** drivers for the shared WebGPU renderer (an OpenGL fallback exists but is slower) |
| Memory | 8 GB recommended |
| CPU | 4 or more cores recommended |

The Linux player uses the same WebGPU renderer as Windows, including the portable temporal AA and compute ray tracing. DLSS and hardware (DXR) ray tracing are Windows Direct3D 11 only. Performance varies by scene, GPU and CPU; see [Platforms & portability](../reference/portability.md).

## Get the builder

Download and extract **DrakanPC-Builder.zip** from a [Drakan PC release](https://github.com/ChristopherVR/Drakan2PC/releases/latest).
Use the extracted directory for the build commands below. Release ZIP installs can check for and install updates from
the game. A Git checkout is useful for development and manual builds.

### Build from a Git checkout

Install Git if your system does not already have it. On Debian/Ubuntu:

```sh
sudo apt update
sudo apt install git
git clone --recursive https://github.com/ChristopherVR/Drakan2PC.git
cd Drakan2PC
```

`--recursive` also checks out `editor/packages/formats`, which the build uses to prepare character motion.
The builder initialises it if a checkout lacks it. GitHub's **Source code** downloads leave it out as well, so the
builder downloads the revision pinned for that release. That needs internet access during the build; the builder ZIP
already contains it.

If you already have a checkout, use it instead of cloning a second copy. Keep the ISO in a stable location; the game continues to read it during play.

## Build from your ISO

Run this from the repository root, replacing the path with your own disc image:

```sh
bash scripts/buildtool/Build-Drakan.sh "/path/to/Drakan.iso"
```

The bootstrap checks for the compiler, CMake, Ninja, Python, PowerShell, Node.js and runtime dependencies. On Debian/Ubuntu it installs missing public packages through `apt-get`, including the audio, graphics and FFmpeg development libraries. It downloads checksum-pinned Python, PowerShell and Node.js tools when required.

When run from a release ZIP, the builder checks its own version against GitHub and shows the release page if a newer
builder is available. The local build continues.

It validates the disc, prepares the generated game code, compiles the Linux runtime and stages the playable installation at `dist/DrakanPC-linux`. The default work directory is `build/final-game`. Allow substantial time for the first compilation and leave the terminal open until it finishes.

The default is two build jobs. If memory is tight, or to leave the PC free for other work, use one:

```sh
bash scripts/buildtool/Build-Drakan.sh "/path/to/Drakan.iso" --jobs 1
```

Do not run simultaneous target builds against the same work directory.

## Launch the game

```sh
./dist/DrakanPC-linux/Play-Drakan.sh
```

Launch from the deployed folder through this script rather than a bare executable in the build tree. Modern title, pause, save/load and PC Settings screens have a portable rendering path; full Windows inventory/map overlay parity remains unfinished.

A first launch from a fresh card goes straight to the title screen. If the game stops at a memory card screen that asks you to press X, it was built from a USA disc; rebuild from the PAL release.

The portable controls include WASD movement, mouse look, Shift to walk, Space to jump, E to use, Q for Quick Inventory, Tab for inventory and arrows for menus. F10 releases mouse capture. Use the in-game controls and key prompts for the current portable mapping; some bindings differ from Windows.

### Controllers

Controllers work through GLFW's built-in copy of the [SDL game controller database](https://github.com/mdqinc/SDL_GameControllerDB).
Plug the controller in before or during play; the first one with a mapping drives the game. `drakan.log` lists every
controller found, with its GUID, and says when one has no mapping. For a controller the game does not recognise, such
as a newer model or one paired over Bluetooth, save the
[current database](https://raw.githubusercontent.com/mdqinc/SDL_GameControllerDB/master/gamecontrollerdb.txt) as
`gamecontrollerdb.txt` next to `drakan_input.ini` and restart the game. The game also reads the
`SDL_GAMECONTROLLERCONFIG` environment variable, which Steam sets for its controller configurations.

![Display settings in the native Linux player](https://github.com/ChristopherVR/Drakan2PC/releases/download/site-media-20261028/display-settings.jpg)

## Build a local AppImage

Use a checkout with `--appimage` support or a builder ZIP that includes it. On x86-64 Linux,
add `--appimage` to the same build command and pass your ISO on the first launch.

```sh
bash scripts/buildtool/Build-Drakan.sh "/path/to/Drakan.iso" --appimage
./build/final-game/DrakanPC-x86_64.AppImage "/path/to/Drakan.iso"
```

When you open the image from a file manager without a remembered ISO, it asks for the disc with the desktop's
file picker (`zenity` or `kdialog`). Without either it needs a terminal for the first launch.

The AppImage still needs the external PAL ISO and the host libraries used for the native build.
The build writes the image under `build/final-game` and leaves the loose Linux play folder alone.
If FUSE is unavailable, run the image with `--appimage-extract-and-run` before the ISO path.
The launcher remembers that path for subsequent launches. Pass a new path if you move the ISO.

Saves, settings, `drakan.log` and mods live under `$XDG_DATA_HOME/drakanpc/appimage`, or
`~/.local/share/drakanpc/appimage` when `XDG_DATA_HOME` is unset. Use that directory's `mods`
folder for additional packs and put a `gamecontrollerdb.txt` there for extra controller mappings. For an optional HD texture pack, set `texture_dir` in the AppImage's
`drakan.ini` to the absolute path of the external texture folder.
To update, rerun the build command with `--appimage`. Replacing the image keeps these files.

## Rebuild and keep your saves

Run the same bootstrap command again. When the existing work directory has been prepared, it automatically requests an incremental build:

```sh
bash scripts/buildtool/Build-Drakan.sh "/path/to/Drakan.iso"
```

Native Linux saves live in the deployed `mc0` folder, with `mc1` used if present. Back up the card folders and INI files with the game closed before updating or moving your installation. See [Saves & updates](saves.md).

## Update the Linux game

Automatic update checks are off by default. Set `check_for_updates = 1` under `[general]` in the play folder's
`drakan.ini` to enable them in the game and the native build script. When a newer release is available, the modern
title screen offers **View changes** and **Download and rebuild**.
The updater checks the GitHub ZIP against the release checksum and rebuilds from the disc image used for the original
build. Keep the ISO drive connected and leave room for a temporary build. The first update creates a managed build
folder, which later updates can reuse. The current game stays available if the rebuild fails. Its saves and settings
carry over when the replacement is ready. The build log is next to the play folder, at `dist/DrakanPC-linux.update.log`
with the default layout.

To use an existing optional texture pack, supply its location:

```sh
bash scripts/buildtool/Build-Drakan.sh "/path/to/Drakan.iso" --texture-dir "/path/to/textures"
```

## Build the browser version on Linux

The same bootstrap can prepare WebAssembly instead:

```sh
bash scripts/buildtool/Build-Drakan.sh "/path/to/Drakan.iso" --web
./dist/DrakanPC-web/Play-Browser.sh
```

Keep the local server running during play. Follow [Play in your browser](browser.md) for hosted-launcher use and browser save-storage rules.

## Common Linux setup problems

- **`ERR_MODULE_NOT_FOUND` for `editor/packages/formats`:** older builders did not fetch the formats sources for a
  GitHub **Source code** download or a checkout made without `--recursive`. Use the builder ZIP, or run
  `git submodule update --init` in a checkout.
- **Stuck at "press X" on the memory card screen:** the build came from a USA disc, which Linux does not support. Rebuild
  from the PAL release in a new work directory.
- **Controller does nothing:** check `drakan.log` for a controller line without a mapping and add a
  `gamecontrollerdb.txt` as described under [Controllers](#controllers).
- **Unsupported architecture:** the bootstrap currently requires x86-64; ARM devices need a separate porting effort.
- **Missing packages on another distribution:** automatic installation is Debian/Ubuntu-specific. Install equivalent compiler, OpenGL/X11, ALSA and FFmpeg development packages; use [Build from source](../../BUILDING.md) for the supported build layout.
- **Compiler killed or out of memory:** retry with `--jobs 1`, close memory-heavy applications and check available RAM/swap. Reuse the same work directory.
- **No display:** the native player needs a graphical session. A headless shell alone cannot show the game. WSL additionally needs a working GUI environment such as WSLg.
- **No sound under WSLg:** check the host sound configuration and the ALSA PulseAudio plugin. The bootstrap includes `libasound2-plugins` for the native target.

For disc validation, moved ISO paths and reproducible bug reports, see [Troubleshooting](troubleshooting.md).
