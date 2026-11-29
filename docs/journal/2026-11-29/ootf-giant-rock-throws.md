# Order of the Flame Giant rock throws

The Grotto quicksave loads with Rynn mounted near one of the Giant encounters. The conversion preserves
the placed `Snow Ball` and `Boulder Damage Player` classes as rigid bodies. In the guest they have handle
type 8 and engine class `0x10010`. The PAL Giant pickup predicate at `0x2e7708` rejects type 8 scenery unless
it has Ground Object class `0x10011` and an explosion generator. The search finds the converted rocks but
rejects them before measuring their bounds. A Giant could still select a nearby eligible barrel.

The PAL runtime selects `giant_pickup_rigid_body` for type 8 rigid bodies while the Order of the Flame
campaign is active. This skips the Ground Object requirement in that predicate. The guest still checks for a
model and limits the candidate size, and the existing Giant states choose the rock, pick it up and throw it.
The change requires only an executable rebuild and uses the installed pack and existing saves.

The scripted replay used a copied Grotto quicksave and held Arokh at two locations to make the comparison
repeatable. The baseline kept the snowballs on the ground and the regular boulders rolled slowly. In the fixed
run a Giant picked up a snowball, entered its throw state and sent the ball toward Arokh. A second Giant
picked up a regular boulder and threw it toward Arokh in the lower cave. The watch log identifies each rigid
body by registry reference and shows both the Giant's in-flight count and the released object's movement.
The installed build repeated both throws and loaded the same quicksave. The replay checked single-player pickup,
release and direction. Logs and captures are under `build/harness/giant-two-before/` and
`build/harness/giant-two-installed/`.
