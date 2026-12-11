# USA parity input and build work

See the [USA parity goal](../../reference/regions.md#usa-parity-goal) for the remaining feature and platform checks.

The guest pad functions still come from the selected profile. Both SDK input integrations now initialize the
Win32, GLFW or browser host backend through the same function. The `BasicInput` integration can run on builds
with those backends. Both integrations now honor `skip_memcard_warning` through the same short Cross pulses.
The pulse stops once the game requests the logo movie.

Fresh builds, incremental builds and Android packaging now use the same ISO boot executable verification.
The Android packager checks the ISO profile against the prepared work directory before setting `DRAKAN_GAME_REGION`.
This closes the implicit PAL default in the Android CMake invocation. The public Android build guard stays in place
until USA touch input and gameplay have been checked on a device. The Linux and browser build guards also remain.

The Windows input and override sources compiled with each generated profile. The Python tests covered both regions,
mismatched work directories, rejection of unverified revisions, and Android CMake profile selection. The C++ profile
and input tests passed. The standard PAL incremental build deployed successfully. With an empty test card and other
automatic button input disabled, the PAL run skipped the warning, reached the title screen and exited cleanly.

The USA ISO supplied afterward verified as SCUS-971.28. Comparing the two executable images identified three more
hooks that can run through the same runtime code. The movie-screen tick keeps the logo and intro slot IDs, the
pending job fields and the close dispatch layout. The projected-fan thunk passes the same arguments to its
relocated emitter, and the scratch slots sit below both loaded images. The terrain chunk drawer still loads its
scale from the view at `+0x3c` through a relocated global. The profiles now declare these capabilities and require
their addresses during configuration.

The incremental build entry point resumed the prepared USA work directory and compiled the Windows executable
into `dist/DrakanPC-usa`. The USA boot run reached the title and quit cleanly with an empty card, the two skip
options enabled and other automatic button input disabled. The PAL and USA Surdana runs reached gameplay and quit
cleanly. Both logged over 40,000 scaled chunk draws with the 1.25x setting and view scale 0.8. With the lowered
clip threshold, the USA run processed over 9,000 clipped fans. The guard reported zero scratch violations and zero
slot collisions. Both verified ISOs failed the other region's incremental build check before the config changed.

The separate Escape test started New Game and observed the 29.970 fps intro cadence, then reached its time limit
without a scripted quit. The boot-logo skip is verified. Escape during the intro remains unverified.

The English system and NPC model containers match byte for byte. The interface containers differ. Prompt
texture records 97 and 124 differ, while 94 and 96 match. Of the English interface text records, 124 match,
62 shared IDs have different payloads, and four IDs are PAL-only. Audit the glyph positions and ID-specific
text substitutions before enabling the shared prompt renderer for USA.
