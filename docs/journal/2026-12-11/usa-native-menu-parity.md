# Windows parity for native menus, subtitles, sound and water

The shared input module now runs native menu mouse updates from either PadMgr integration. The USA profile
maps the native active screen, render view, engine context, captured widget, text measurement, sound and
message dispatch. The menu widget fields match in the paired routines. The slider skin table and UI sound
position match byte for byte. The inventory and map still need their own guest layout verification.

Both Windows builds used the same mouse recipe on separate copies of their Surdana saves. They clicked
Load Game, clicked Next to open page 2, activated Slot 5, and clicked Options in the pause menu. The USA
Audio menu also accepted a drag that moved Master Volume from 100 to 16 while Music Volume stayed at 80.

Both executables have the same twelve serialized Options fields. A stock USA Save Settings operation also
confirmed the same version and file format. The shared autosave now restores and persists those fields and
closes Options directly. In paired runs, Master Volume started at 70 and Music Volume at 37. Each drag
changed Master Volume, left Music Volume at 37, and wrote the values to the host INI and the title's own
save directory. A fresh process with a fresh card restored the changed values.

The native Controls labels use the same layout and text hooks. RAM captures matched the expected Rynn and
Arokh coordinates for the PAL 512-unit and USA 640-unit canvases.

The five focused CTest targets for input, both disc profiles, save pages and the save/load UI passed.
Private traces and cards are in `build/harness/native-menu-mouse`.

## English narration

The English intro narration descriptor and audio resource are identical on both discs. The same playback observer
and SPU2 cue clock now run in both profiles. The native Show Subtitles value is at the same offset in each
profile's options block. Intro playback on PAL and USA displayed the first caption at 6.430 s and 6.450 s after
key-on respectively. With Show Subtitles off, the audio still started and caption output stayed off.

The 84-second ending uses the same voice recording at different sample rates. Comparing decoded audio showed
offsets of about 38 ms through the first 67 seconds and 128 ms near the end, with several edits between them.
The live ending is still to check.

## Gameplay dialogue presentation

The subtitle draw entry, nine resume sites, and display-buffer offsets match between releases. Each profile
routes the guest draw to the same text cleanup and ordered renderer markers, independently of the other scene
hooks. Native opening dialogue exercised the renderer at 1.0 and 1.4 on PAL and USA.

At 1.4 the long USA caption originally reached the edge of the 4:3 view. The renderer now uses the longest line
measured by the guest's font routine to fit the text horizontally and retain the selected height. Replays from both
deployed Windows builds displayed both captions and exited cleanly. The same USA caption retained visible margins,
and the sampled PAL caption kept its previous layout.

## Independent Voice and Effects volume

Both sound engines use the same instance and descriptor offsets for the sound ID, category, subtitle text
and speech data. The shared volume hook uses the profile's SetGain address. The positional sound debug
probes still depend on PAL globals.

In both Windows builds, the gain trace measured the narration and gameplay effects at 25% and 50% of native
gain respectively. Menu sounds that bypass these controls retained their native gain. The runs kept SPU2
output active and used separate cards and INIs.

## Cloth cadence and drag

The cloth step, rebase, constraint and collision routines have identical object fields and mapped world delta-time
globals. The shared hook ran during Surdana walks on both releases. The PAL trace showed held passes at its higher
world cadence. The USA trace showed real steps at its native cadence. Both eased the drag on moving cloth.

## Stock water texture coordinates

All eight PAL water-origin patch locations match the unpatched USA instructions byte for byte at a displacement
of -0x60. The config generator carries over just these audited sites. This gives both the VU water path and the
CPU clipping path the same signed texture-origin correction. The configuration test checks every site and value.
The USA build applied all eight patches, recompiled one translation unit, and deployed through the standard builder.

The instruction sites for the giant pickup, Grotto ladder and wide terrain chunks variants also matched, including
all guarded immediates. Each still needs its associated runtime hooks and guest layout audited before activation.

## Platform verification

The Android profile and packaging tests pass with both disc identities. The local Android build reached the
WebGPU dependency download, which failed in this environment, and ADB could not start its local server. WSL
reported `E_ACCESSDENIED` when listing distributions. The Linux, browser and Android USA gates therefore remain
in the public builders. The closure criteria and outstanding Windows work are tracked in [Disc regions](../../reference/regions.md).
