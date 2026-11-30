# Order of the Flame arrow effects

The PC arrow records name the original flight and impact effects. The conversion had omitted most stream and
follower classes and both Ground Pounder impact flashes. The original arrow lights were present, but the PAL
light initializer at `0x371198` rejected their tier-2 requirement. A replay of the Alwarren quicksave measured
the running game at tier 1 and observed the initializer returning failure on the arrow lights.

The converter now carries over the original flame, trail and trail-link classes, the Magic and Energy followers,
and the Ground Pounder flashes. It uses the first original texture on the Flame Arrow's texture-carrier model
for PAL's single particle-texture field. Arrow light colors, intensity, radius, and timing come from the original
records. Their required tier is lowered to 1 after template selection, and a cloned arrow light with a marker
model is emitted without the model. This keeps the existing light class IDs and field layouts available to saves.

| Projectile | Original flight or smoke effects | Original light |
| --- | --- | --- |
| Standard | Fork Arrow Blur | None |
| Flame | Arrow Fire and Flame Arrow Trail | Fire Arrow Light |
| Explosive | Explosive Arrow Trail | Fire Arrow Light |
| Freeze | Ice Arrow Trail and Freeze Arrow FX | Ice Arrow Light |
| Poison | Poison Arrow Trail smoke | Poison Arrow Light |
| Magic | Six M Followers and their bow trails | Magic Bow Light |
| Campaign Energy | Four E Followers and their bow trails | Energy Bow Light |
| Lesser Ground Pounder Energy | Four multiplayer E Followers and the original multiplayer trail | Energy Bow Light |
| Greater Ground Pounder Energy | Four multiplayer G E Followers and the original multiplayer trail | G Energy Bow Light |

The rebuilt campaign preserved save build `493b53de681b8791` at revision 9 and added 35 class records.
The installed pack matches the tested candidate. The format suite passed all 874 tests.

Native replays loaded a copied Alwarren quicksave, equipped the Long, Heavy and Speed Bows through Modern
Inventory, and fired all nine arrow classes with each bow. The game created the original trails, trail links,
followers, smoke and impact actors. The Flame Arrow's particle emitter was active in two flight samples.
The Alwarren captures show the different light colors on the cave walls. The Standard Arrow retains its
original blur and has no travelling light.

Fresh Ruined Village starts equipped the Energy Bow and both Ground Pounders. Each fired its own built-in
projectile twice and left all nine carried quivers untouched. Both Ground Pounders updated the native camera
flash state on both impacts. The flash event writes its color and falloff into the camera state and then
releases the transient actor. RAM snapshots show the different original colors and the 1–2 LU falloff.

The source and converted effect graphs, replays, screenshots, and validation scripts are under
`build/review/ootf-arrow-fx/`. The Alwarren runs are `candidate-long/`, `deployed-heavy/`, and
`deployed-speed/`. The charged bow replays are `flashcheck-energy/`, `flashcheck-greater/`, and
`flashcheck-lesser/`.
