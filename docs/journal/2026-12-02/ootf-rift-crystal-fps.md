# Rift Crystal underground frame rate

Order of the Flame Slot 33 restores Rynn to a stone chamber in Rift Crystal. The far-land search expanded its
11 authored terrain layers to 77. The search checks ground heights, so it missed the stone walls built from models.
The extra layers brought models from nearby chambers into the draw. On the EE thread, object rendering accounted for
83% of 4,102 stack samples. Per-vertex lighting accounted for most of that time. Disabling the far-land search in a
separate run restored about 70 FPS with ray effects on.

Rift Crystal now uses its authored scenery lists at every view distance. The game selects this policy after a
successful level load. Other levels still use the configured far-scenery search.

DXR also skips packing reconstructed frame triangles when the land ray masks exclude them and no visible water can
use them. The saved view submitted 865 model instances and about 154,000 reconstructed triangles before the fixes.
The updated view submits about 644 model instances and excludes about 9,000 reconstructed triangles from packing.
The nearby water view still uses its reconstructed geometry for reflections.

## Verification

The benchmark restores the same Slot 33 from a copied card with D3D11 at 3840 × 2160. DLSS and VSync were off. Audio,
HD textures, modern water, ray shadows, and reflections were on. It counts completed world flips over full two-second
windows in the stationary chamber after the save restore. Five alternating pairs gave a median of 18.47 FPS
(18.07 to 18.73) before and 70.25 FPS (70.07 to 70.64) after. Two other pairs overlapped a scripted play check and
were replaced. The player's Slot 33 and graphics settings matched their hashes from before the tests.

The scripted camera turn and the nearby corridor check captured the chamber, torches, doors, and corridor. The
corridor contains visible water in the ray pass and ran at about 40 FPS with profiling enabled. At the Ruined Village
river overlook, the far-land search expanded the 100 authored layers to 150. The DXR rendering test produced
7,962,624 identical bytes with frame packing enabled and skipped. The far-land, scene model, and DXR watchdog
tests passed.

The logs and screenshots are under `build/rift-underground-bench/` and `build/harness/`.
