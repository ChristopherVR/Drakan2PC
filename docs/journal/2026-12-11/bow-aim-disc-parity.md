# Native bow controls on PAL and USA

The Windows replays loaded each disc's own Surdana quicksave with the Short Wood Bow equipped. In Modern
mode, holding the left mouse button drew the bow and changed the target FOV from 80 to 68 degrees. Both held
screens still showed 199 arrows and drew the host crosshair. Releasing the button launched one aimed arrow
and restored the 80-degree target. The launch vectors matched to within 0.001 per axis in this replay.

A second replay used the Order of the Flame bow style in the stock campaign. Both Windows builds opened
the native first-person sight at 40 degrees, and the profiled sight finalizer corrected the vertical component
of the view basis at zero mouse pitch. PAL moved 1,338 game units and USA moved 1,347 with the sight open.
Both returned to their standing animation on release, fired from the sight and closed it. The two discs
share the camera and bow actor fields used for this check. The USA player's cached bow motions and shot
channel are four bytes earlier than PAL's. Native motion, property-reader, sight and attack callbacks use
verified disc addresses and return sites.

The imported campaign's quiver HUD and automatic targeting against live enemies still need paired checks.
