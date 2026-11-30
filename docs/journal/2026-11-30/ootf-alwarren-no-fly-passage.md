# Arokh stays grounded in Alwarren's upper passage

The saved ledge is above the waterfall on the route back from Tuiri's Soul
Crystal. The original PC walkthrough describes following the falls and river
on Arokh, then landing at the fork. The no-fly state prevents that flight in
this checkpoint. [Original PC walkthrough](https://gamefaqs.gamespot.com/pc/61696-drakan-order-of-the-flame/faqs/7852)

The 12:22 quicksave in Order of the Flame Slot 33 loads with Rynn mounted near
`(541179, 99191, 477461)`. On a copy of the card, Space set the takeoff command
at Arokh's instance `+0x50c` to `1`. His grounded word at `+0x9c` stayed at `1`.
The camera had gameplay control and the actor was on the update list.

Arokh's instance word `+0x590` had bit `0x1` set immediately after load. The
grounded controller calls `0x26f408` for takeoff. That routine calls `0x26f030`,
which returns failure while the bit is set, before its clearance check.

The original PC level and the installed conversion both place a repeatable
No-Fly Zone detector, object 3051, at `(537600, 100024, 449536)` on the approach
to this section. At the saved position both versions have the same floor and
roof, at roughly `98461` and `109492` world units. The original Alwarren flight
ceiling is `125000`.

The `clear-bit` replay zeroed the instance word in RAM on a private copy. No
placement command ran. Arokh took off with Space at the saved position, rose
from `99192` to `103515`, then flew toward the falls. His grounded word became
`0`. The original quicksave has the value `1` in that word at load.

In the installed build, detector 3051 uses the sign of the actor's position
along the detector's transformed forward axis. Its axis lies along world X.
The `sides` replay observed native calls to `0x3d3968` with `1` on the west
side and `0` on the east side. The east-side call cleared the takeoff restriction.
The diagnostic used placement near the detector. It did not establish the
route that originally set the flag, or compare the detector's direction in a
running copy of the original PC game.

From the saved heading, backing up, turning right, and walking Arokh along
the left side of the bend moved him about 30,000 world units to
`(534079, 99741, 448528)`. The takeoff restriction was still active there.
Holding Ctrl dismounted Rynn. This route did not clear the flag by itself.

The 12:36 quicksave reproduced the problem at `(542874, 99741, 478934)`.
It carried `0x400001` in the dragon flag word. The PAL runtime now clears
bit `0x1` when the mounted player requests takeoff on the upper waterfall
ledge in Alwarren. The native takeoff routine still checks clearance, and the
other dragon flags remain intact. The fix also runs after a reload of an older
save because it applies when the player presses Space.

All three quicksave copies rose under normal controls with the rebuilt game.
In the 12:36 replay, Arokh climbed about 7,100 world units after both a title
load and an in-game quickload. The installed build also replayed the 12:41
quicksave and climbed about 7,100 units. A control inside the low tunnel still
received Space and stayed grounded with the flag set.

The replays used the deployed executable and a private card. Evidence is under
`build/harness/alwarren-*flight-*`, with the level comparison under
`build/alwarren-latest-flight/`. Run `python build/alwarren-latest-flight/verify.py`
to check the original investigation. Run `python build/alwarren-latest-flight/verify-fix.py`
to check the installed build replays and the deployment save hash.
