# Grimstone Mines drop bridge used the Succubus Lair platform

The 16:44 quicksave starts on the east ledge in the lower chamber, after the four generator levers have registered.
Rynn could see bridge platform 871 to the left of the wheel on cable 543. Running jumps along the route fell short of
the deck. The earlier winch platform 859 uses the same class. Both placements, their scales, and their cable links
match the PC level data.

The installed pack's `RESOURES.ODB` class 17351 (`platform`, engine 17) pointed to model 7097, `finalplatform`, from
Succubus Lair. The PC Grimstone class points to `ElevatorPlatform01`, whose deck is 1.5 by 1.5 level units with the
cable mount centred on the deck. The converter had imported both meshes but folded the classes because their names,
engines, and defaults match. The smaller `finalplatform` deck also has a different pivot, so moving the rope would
leave the underlying collision and reach problem in place.

The class plan now includes the converted model reference for ground-object class families used as rope loads. The
pack converter records compatible object class splits in the existing save revisions so saved rope loads take the same
class as freshly placed ones. The cable length, swing and drop timing still come from the level.

The rebuilt pack kept save build `493b53de681b8791`. Revision 6 assigns the two Grimstone deck objects to the new
class 18675 and leaves Succubus Lair's `finalplatform` on class 17351. The game reported both Grimstone objects
reclassed when the owner's quicksave loaded.

In `build/review/bridge/runs/bridge-ledge-f`, the harness aligned Rynn on the same east ledge (about 80 units from the
saved launch point). Input alone then took her onto the bridge at x 222109, y 31857, z 225174 and onto the west ledge
at x 218913, z 225755. The ground query on landing returned y 31222, and Rynn came to rest beside the green crystals.
The route goes slightly left towards the nearer corner of the west ledge. The second jump needs a run-up on the deck
and a late takeoff, before the drop timer expires. The recipe is `build/review/bridge/ledge-f.txt`.

In `build/review/bridge/runs/pulley-raise`, the earlier lever still wound its cable. The restored grate rose from
y 44522 to 49263 during the first eight seconds of the lift, with the wheel rising alongside it.
