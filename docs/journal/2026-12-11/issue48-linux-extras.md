# Issue #48 Linux extras

The Linux install guide mentioned an external texture pack without explaining where it comes from. It also pointed
AppImage users to the mods folder without explaining how to add the original PC campaign.

The existing texture workflow accepts a native Linux upscaler through `hd_pack.py upscale --exe`. The same PAL pack
can be reused across Windows and Linux. An absolute `[video] texture_dir` works for both Linux launchers, including
the AppImage, which stores its INI outside the image.

The existing `extras.py ootf` converter takes the player's PC game files and PAL ISO. The private mod installer can
activate the resulting ZIP in either Linux data folder and checks save compatibility when replacing an installed
pack. The [Linux guide](../../guides/linux.md#order-of-the-flame) now gives both paths.

## Guided Linux setup

An interactive Linux builder run asks for the omitted ISO and extras. Explicit options bypass their corresponding
questions. The native and AppImage paths both call the existing campaign converter, private pack installer and HD
pipeline. AppImage extras live in the persistent data folder. The browser target and transactional updates keep
their existing asset handling. The HD pipeline reindexes the selected disc and campaign on Linux while retaining
completed output textures for resuming.

## USA discs on Linux

The USA profile already had a mapped pad hook, but its installation was compiled only on Windows. The hook now uses
the same host input setup as the PAL path, including GLFW on Linux. The native and AppImage builders accept the
verified USA ISO and keep their outputs and AppImage data separate from PAL. HD generation uses the selected disc.
Order of the Flame targets PAL, as do the browser and Android builders. A full USA Linux play test remains open.
