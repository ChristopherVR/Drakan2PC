# Rift Crystal targeting and Test of Lightning

Slot 33 (`EE359F427225`) starts with Rynn at the lightning trial entrance. Middle-click selected two dungeon corner pieces
named `Left Turn` (resource `0x3423a`, Ground Object `0x10011`). Both had zero HP. The native hit handler already ignores
damage to Ground Objects at zero HP. The port now uses that rule in the shared native targeting check for Order of the
Flame, for both a current target and a new candidate. In the rebuilt game, repeated middle-clicks from the doorway at
three headings left the target slot empty. Near an active knight, middle-click acquired its slot and a second click
cleared it. `input_test` and `dragon_lock_test` passed.

The trial's western and eastern floor plates each count once. Both must go down before the lightning stops and the
exit gate rises. The original generator releases every 0.5 seconds. With damage enabled and Banded Mail equipped, the
original quicksave replay took four 24-HP strikes and died before reaching the first plate. The save's Health Elixirs
work on quick slot 2 and restore 25 HP when the drinking animation finishes. Successive hits in the original replay
left too little time to finish drinking. The original PC walkthrough describes a timed crossing with healing.
[Order of the Flame walkthrough](https://cdn.nivoli.com/the-spoiler/ACTION/Surreal/drakan.2.html)

A test pack increased the release period of `Lightning Room Genorator` from 0.5 to 2.25 seconds. An A/B replay walked
from the copied quicksave using the same controls, path, and quick-slot policy. The slower trial activated both native
plates and crossed the open gate with 51 HP. No placement or invulnerability was used in that replay. This experiment
was reverted when the owner asked to preserve the original trial timing.

The optional recovery card was made separately. Test placement and invulnerability let Rynn trigger both native
plates. The card then reloaded with damage enabled, and Rynn walked through the gate before saving again. A further
reload started beyond the gate and normal movement took her farther down the passage. The original Slot 33 file
matched its initial SHA-256. Replays and private save copies are under `build/rift-lightning`.

## Normal installation

The normal `dist/DrakanPC/drakan.exe` includes the target check. The doorway replay left Rynn's target slot empty at
every tested heading. After restoring the original pack, the normal executable loaded a private copy of the player's
latest Slot 33 save (`18D77A8768FB`) with F8. The lightning generator read 0.5 seconds in the restored game. All 208
save and settings file hashes matched the pre-install snapshot.

Replays from the latest quicksave tried running jumps and quick-slot healing at both 30 and 60 world updates per
second. Each run took four 24-HP hits and died before the first plate. The save carries three Health Elixirs and
Banded Mail. The nearby converted Invulnerability Potion before the trial has no terrain layer at its location, and
the other one is in a chest after the trial. A reliable damage-enabled route from this save at the original timing is
still unverified.

## Original PC bolt behavior restored

The retail PC bolt starts along the emitter's facing. It searches for attractors in a forward cone, and the authored
`Lightning Trap 01` has zero branch probability. The converted bolt inherited random targeting and direction plus
four branches from the Drakan 2 template. The converter now disables both template additions for this class and
retains forward attraction. The installed overlay changes exactly those two fields in one record. The generator's
0.5-second release period, the bolt's three 0.1-second animation frames, and its raw 40 damage match the PC data.
The comparison used the original PC level, class data and engine routines. The retail executable reached its menu under
Wine. Its room was not played there.

The normal executable loaded a copy of Slot 33 with F8 and the installed pack. The successful uncapped run stayed near
the center of the west passage, held each plate until the counter moved from 2 to 1 to 0, and crossed the gate with
27 HP. It took six 24-HP hits and used the three Health Elixirs on quick slot 2. The same route and healing policy
with the previous archive died at the west plate before the counter moved. A separate installed run at 60 Hz
finished with 51 HP. The replays used ordinary controls and active damage. The user's save SHA-256 remained
`18D77A8768FB25016D955B5750154E6D1997171CF87543BF99D9452F60ADE333`. The 30 Hz diagnostic run reached the east passage
but overshot the small plate and died before activating it. Evidence is under `build/rift-lightning`.
