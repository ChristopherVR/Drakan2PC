# Missing special-arrow flight effects

The installed Order of the Flame pack lacked `Arrow Fire`, `Flame Arrow Trail`, and the other imported
flight effects described in the November 30 review. Both Flaming and Explosive Arrows launched and used one
arrow from the selected quiver in the Rift Crystal replay. The projectile models already had strip display
lists and textures. The installed Flame Arrow's `Special Effect` list contained only `Fire Arrow Light`,
which required quality tier 2. The converter now imports the other effects and lowers the light requirement
to tier 1. See [the original effect conversion](../2026-11-30/ootf-arrow-effects.md).

A fresh conversion supplied 35 missing effect classes. The update carries over those classes and 13 updated
arrow and light records. The two affected class banks received matching field lists.
The pack kept build `493b53de681b8791`, revision 9, and every other archive entry, including level data,
models, textures, and map previews. The pack installer applied the tested update to `dist/DrakanPC/mods`.
All 876 format tests passed.

The Direct3D 11 replays used copies of Rift Crystal Slot 33. Aimed shots crossed the side passage and hit
its far wall before and after the restoration. The restored shot created the Flame Arrow emitter, light,
trail, and trail links. The travelling light is visible on the ceiling in the sighted replay.
After installation, a new run from `dist/DrakanPC` verified that Flaming and Explosive Arrows each consumed
one arrow and spawned their respective trail actors. The live Slot 33 file matched its original hash.

A second comparison used a private Wartok Canyons save. The restored pack showed a flame sprite against
the sky after release. The projectile shaft remained difficult to distinguish. Both shots consumed one
Flaming Arrow. The game used scripted placement and playtest invulnerability for the outdoor comparison.
The logs, frames, `flame-arrow-before-after.jpg`, and the original pack backup are under
`build/arrow-flight-review/`.
