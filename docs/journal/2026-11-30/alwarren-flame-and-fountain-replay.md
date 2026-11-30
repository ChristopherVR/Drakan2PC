# Alwarren flame and fountain quicksave replay

The 14:35 Slot 33 quicksave places Rynn beside the fountain and Barrier Crystal 5. The replay used a copy of the save and the installed build. The original and replay copies matched SHA-256 `313a99528477b7a23ff58e2377ef286d6b6caf4b3a09d9757cb69377b12e4e45`.

## Crystal flames

- **Damage.** The PAL visibility repair writes zero to the damage field of each flame it restores. All 91 restored emitters across the six crystal sites had zero damage in RAM. The PC class and the installed class record both specify 1,000 HP per second before the repair runs.
- **Shutdown.** Barrier Crystal 2 was already in Rynn's inventory while the 18 emitters at its pedestal remained on. The pickup starts the pillar logic. The authored fountain chain uses piece 1989 and timers 1987 and 1993 to turn off the 18 emitters by Barrier Crystal 5. In the no-input replay, that ring went from 18 active emitters to zero while Crystal 5 stayed on its clasp.
- **Sound.** The PC flame emitter leaves `Start Sound` and `Looped Sound` empty. Separate timer-linked sound objects beside Crystal 1 reference `magFlameLoop_1` and `RuneFlame_2`. The converted emitter adds a looped sound, and a replay with audio tracing showed the runtime starting that loop at the fountain flame positions.
- **Appearance.** The PC emitter has two particle textures and a zero lifetime field. The installed emitter has one texture and a 0.5-second lifetime. The converter uses that lifetime to avoid a hang in the PS2 particle spawner. The exact appearance of the running PC effect remains unverified.

## Fountain

The latest quicksave already has `WaterFlood Morph` in progress. An uninterrupted replay advanced the morph to its 13-second endpoint and shut off the fountain's flames. Captures from the same position show the chamber floor remaining visibly dry with both modern and native water rendering. Two attempts to trigger the fountain from an earlier save left its water morph idle.

The installed level retains the morph's `startwater` and `endwater` layers and their original vertex heights of 47,142 and 47,800. The installed `WaterParticles1` placement has texture reference `0` where the PC source names texture `5666`. This is a separate missing reference in the fountain spray. The cause of the missing visible water surface remains open.

The no-input replays, RAM snapshots, and matched screenshots are under `D:/Codex-Alwarren-Followup/fountain-no-strike` and `D:/Codex-Alwarren-Followup/fountain-native-water`. The audio trace is under `D:/Codex-Alwarren-Followup/fountain-strike`.

## Fix and deployed replay

The converter relocates both source flame textures and the fountain spray texture. It clears the particle emitter's inherited loop while preserving the level's separate timer-linked sound objects. The runtime also suppresses the inherited loop during old-save restore. The audio trace showed the authored sound object playing and zero starts of the inherited loop.

The runtime binds the saved WaterFlood Morph clock to the planar startwater layer's height. The water rose to 47,800 in both the native and modern water renderers. The copied 14:35 save replayed the rise. The copied 15:11 save restored the completed fill and the extinguished fountain emitters.

Restoring the damage value alone left Rynn at 46 HP when she crossed the flames. The compatibility path now applies the authored rate through Rynn's damage handler when she intersects an active jet. The contact volume uses a 210-unit horizontal radius and 1,100 units of vertical reach. Walking through an active jet on the deployed build took her from 46 to 13 HP. Standing at an extinguished jet left her at 46 HP.

The installed 15:11 quicksave, its input snapshot, and the replay copy all matched SHA-256 `e09c37628313372a1b8a52afbf35a5eb6679b6b29b4107566754bab9caa30cd5`. The deployed replays and comparison are under `D:/Codex-Alwarren-Followup/deployed-latest-quicksave` and `D:/Codex-Alwarren-Followup/deployed-fountain-modern`.
