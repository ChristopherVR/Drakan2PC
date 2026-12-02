# Test of Lightning at the Rift Crystal quicksave

Order of the Flame Slot 33 (`EE359F427225`) restores Rynn at the entrance to the Test of Lightning with 96 HP.
Enter the chamber and step on the raised floor tile at the end of each side passage, left and right of the pillar.
The second press stops the lightning and raises the gate across from the entry. The map now shows this hint.
[Original PC walkthrough](https://gamefaqs.gamespot.com/pc/61696-drakan-order-of-the-flame/faqs/7852)

The generator keeps firing while the trial is active. The original level specifies a half-second release period
and 40 raw damage per bolt. The converted trap kept both values. In the damage-enabled replay, Rynn lost 24 HP
per hit and died in four strikes. This save carries three Health Elixirs in quick slot 2.

The two tile models are offset from their object origins. In the installed conversion their top surfaces are
centred near `(147042, 139895)` and `(167522, 139895)` in the horizontal plane. Placement probes on a private card
with test invulnerability let each native tile sink 70 units. The counter went from 2 to 1 to 0, both gates rose,
and the trap stopped calling the damage handler. The restore, plate, gate, and map captures are under
`build/rift-lightning/real-plate-proof` and `build/rift-lightning/verify-new`.
The damage-enabled scripted crossing tried the quick-slot elixirs. Rynn died before reaching both plates, and the
health trace recorded no healing before death.
Its movement and health trace is under `build/rift-lightning/crossing-entered`.

## Rendering performance

DXR scheduled the opaque reflection filter even when none of the available materials could return glossy
reflection radiance. The pass now uses the same material classification as WebGPU to skip that work. It retains
the old dispatch when diffuse GI is enabled, a coverage diagnostic is active, or the GPU supplies geometry whose
materials the CPU cannot inspect. Water reflections and ray shadows remain available.

At the saved doorway with D3D11, 3840 × 2160 output, 5× internal scale, and ray shadows and reflections enabled,
GPU timestamp medians over 120 warmed passes per setting fell from 1.279 to 0.452 ms for composition and 3.700
to 2.808 ms for the full DXR pass. The two runs used the same executable. The effect masks confirm the opaque
reflection pass was skipped. The doorway screenshots match visually with different torch animation phases.
The DXR rendering, watchdog, and game UI tests passed.

Five alternating launches per setting counted completed world flips over four-second windows after restore and
DXR warmup. The medians were 79.95 FPS before (78.36–80.65) and 79.23 FPS after (78.83–80.58). The ranges overlap,
so the GPU saving did not produce a measurable change in stationary gameplay throughput. The tests retained the
player's display and ray settings. Slot 33, `drakan.ini`, and the benchmark executable matched their input hashes.
Logs and screenshots are under `build/rift-lightning`.
