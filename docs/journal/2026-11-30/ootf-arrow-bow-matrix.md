# Order of the Flame arrow and bow checks

The test used the deployed PAL executable and Order of the Flame pack (build `493b53de681b8791`, save revision 8).
Long, Heavy and Speed Bows were equipped through Modern Inventory in copied Alwarren saves. The loadout carried
one arrow per quiver class so the native selector could move to another stack after firing. Native New Game created
the three charge-powered bows from their class defaults in a temporary Intro loadout. Rynn carried each bow and
all nine quiver classes into Ruined Village.

The firing checks matched the nocked resource and model in RAM or the native creation trace to the launch, then
checked ammunition before and after firing. The level's live resource table resolved the native spawn indices.
The effects column lists actors created during the terrain shots. Comparing original PC rendering or testing
enemy damage and status effects would require separate play checks.

## Carried arrows

Long, Heavy and Speed each fired all nine projectile classes, for 27 bow and quiver pairings. The Long Bow
used all nine stacks in one run. Heavy and Speed fired eight types in their mixed loadouts and the Lesser
Ground Pounder's energy arrow in a follow-up loadout containing only that type.

On the copied Alwarren play save, using Equip on plain Arrows changed the Long Bow's nock to Standard Arrow
and the next shot took the stack from 20 to 19. Using Equip on Magic Arrows then changed the nock to Magic
Arrow and the next shot took that stack from 10 to 9. The Modern Inventory action log reported both equip
actions as refused, even though both ammo changes took effect.

| Inventory item | Projectile class and model | Effects created | Modern and Original Inventory |
| --- | --- | --- | --- |
| Arrows | Standard Arrow, 18211 / 8027 | Fork Arrow Blur and impact particles | Stock quiver |
| Flaming Arrows | Flame Arrow, 18175 / 8000 | Fire Ball Explosion particles and broken-arrow pieces | Blank |
| Explosive Arrows | Explosive Arrow, 18184 / 8009 | Fire ring, three explosion effects and blast radius | Blank |
| Magic Arrows | Magic Arrow, 18189 / 8013 | Energy Bow Explosion Ring | Stock quiver |
| Ice Arrows | Freeze Arrow, 18191 / 8015 | Freeze Arrow FX, ice shockwave and two ice balls | Stock quiver |
| Poison Arrows | Poison Gas Arrow, 18217 / 8032 | Poison Arrow Trail, about 30 instances per terrain shot | Blank |
| Energy Arrow Quiver (18180) | Energy Arrow, 18429 / 8217 | Energy ring and Fire Ball Explosion Damage | Stock quiver |
| GEnergy Arrow Quiver (18322) | GEnergy Arrow, 18573 / 8217 | Greater Ground Pounder ring, explosion ball and blast radius | Stock quiver |
| Energy Arrow Quiver (18323) | Energy Arrow, 18576 / 8217 | Lesser Ground Pounder ring, explosion ball and blast radius | Stock quiver |

The three energy projectiles share the original PC Energy Arrow model. Their projectile classes and effect
references differ. The converted pack uses the stock quiver model for all three energy quivers and standard arrows.
The loader also substitutes it for Magic and Freeze after their converted models drew blank. The PC Resources
bank has six different models for standard, Flame, Explosive, Magic, Freeze and Poison quivers.

The bow and armour drew alongside the blank quiver cells. In the Original Inventory capture, selecting Poison
Arrows shows the name and stats while the cell and detail preview stay blank.

Most special-arrow light requests returned a null actor in the terrain-shot traces. Flame and Explosive share
the Fire Arrow Light request. Freeze, Poison, Magic and the energy variants request ice, poison, magic or energy
lights. The PC classes have additional references that are missing in the port, including burn, freeze and poison
damage-effect links. The timed Long Bow captures show a visible orange spark burst for Explosive Arrows. Much of
the flight and impact detail is hard to see from the third-person camera in this location.

## Charge-powered bows

| Bow | Projectile fired | Carried quivers |
| --- | --- | --- |
| Energy Bow | Energy Arrow, class 18429 | All nine counts held steady across two shots |
| Greater Ground Pounder Bow (DragonStrife) | GEnergy Arrow, class 18573 | All nine counts held steady across two shots |
| Lesser Ground Pounder (Ground Pounder) | Energy Arrow, class 18576 | All nine counts held steady across two shots |

The Energy Bow's displayed charges went from 50 to 48. The two Ground Pounders display as indestructible.
The PAL bow path supplies fixed projectiles for these three bows. The Explosive Bow, FlameBow and Stealth Bow
records in the PC source lack matching bow entries in this deployed pack. Sword Sanctum trap arrows lack carried
quivers and fall outside the matrix.

## Evidence

`build/review/ootf-arrow-matrix/` contains the recipes, class audit, screenshots, compact RAM observations and
native spawn logs. `inventory-preview.png` and `original-icons/original_quivers.png` show the two grids with
all nine quiver records loaded. `results.txt` records the matrix checks. The mixed runs are `long-steady`,
`heavy-steady` and `speed-steady`. The follow-ups are `heavyonly-final` and `speedonly-final`. The manual
ammo change is `manual-selection`. The charge-powered runs are `energy-charged-final`,
`greater-charged-final` and `lesser-charged-final`. `impact-sheet.png` shows five successive captures around
each of the nine Long Bow shots in `long-fx-capture`.

Executable SHA-256 `18090e265f9b97a76e62746e9831ba9311765129cae710dbef9c18625f5a3f67`.
Pack SHA-256 `ec7ae00186fbc4038c222794f6bdc50ad39e9355244f5cdc8907acf97b5d72eb`.
